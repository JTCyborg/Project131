#include "project131_bridge_runtime.h"
#include "isa_bridge_device.h"
#include "bridge_session.h"
#include <new>
#include <string.h>

using namespace i486::bridge;

namespace {
static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] | ((uint16_t)p[1] << 8)); }
static void put16(uint8_t *p, uint16_t v) { p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); }
static uint32_t get32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static void put32(uint8_t *p, uint32_t v) {
    p[0]=(uint8_t)v; p[1]=(uint8_t)(v>>8); p[2]=(uint8_t)(v>>16); p[3]=(uint8_t)(v>>24);
}
static int publish_hello(SessionNegotiator &s, Endpoint ep, const uint8_t *q, uint16_t n) {
    if (!q || n != 9) return 0x02;
    Hello h;
    h.endpoint_id=get16(q); h.protocol_major=q[2]; h.protocol_minor=q[3];
    h.capabilities=get32(q+4); h.requested_role=(RequestedRole)q[8];
    return s.publish_hello(ep,h) ? 0x00 : 0x02;
}
static int confirm(SessionNegotiator &s, Endpoint ep, const uint8_t *q, uint16_t n) {
    if (!q || n != 5) return 0x02;
    const uint32_t generation=get32(q);
    const SessionSnapshot x=s.snapshot();
    if(generation!=x.generation) return 0x0A;
    if(x.state==SESSION_ROLE_CONFLICT) return 0x09;
    if(x.state!=SESSION_NEGOTIATING) return 0x06;
    return s.confirm_role(ep,generation,(RequestedRole)q[4]) ? 0x00 : 0x09;
}
static int transfer_block(BridgeMemory &memory, const SessionNegotiator &session,
                           Endpoint endpoint, uint8_t op, const uint8_t *q,
                           uint16_t n, uint8_t *out, uint16_t *outn) {
    if (!outn) return 0x08;
    *outn = 0;
    const SessionSnapshot state = session.snapshot();
    if (state.state != SESSION_READY) return 0x06;
    if ((state.negotiated_capabilities & 0x0cU) != 0x0cU) return 0x07;
    if (!q || !out) return 0x02;
    if (op == 0x20) {
        if (n != 6) return 0x02;
        const uint32_t offset = get32(q);
        const uint16_t length = get16(q + 4);
        if (!length || length > 250) return 0x02;
        if (offset > BRIDGE_RAM_SIZE || length > BRIDGE_RAM_SIZE - offset)
            return 0x04;
        if (!memory.read_physical(offset, out, length)) return 0x04;
        *outn = length;
        return 0x00;
    }
    if (op == 0x21) {
        if (n < 7) return 0x02;
        const uint32_t offset = get32(q);
        const uint16_t length = get16(q + 4);
        if (!length || length > 250 || n != (uint16_t)(6U + length))
            return 0x02;
        if (offset > BRIDGE_RAM_SIZE || length > BRIDGE_RAM_SIZE - offset)
            return 0x04;
        if (!memory.write_physical(offset, q + 6, length)) return 0x04;
        put16(out, length);
        *outn = 2;
        return 0x00;
    }
    return 0x01;
}
static uint16_t write_status(const SessionNegotiator &s, uint8_t *out) {
    const SessionSnapshot x=s.snapshot();
    out[0]=(uint8_t)x.state;
    put32(out+1,x.generation);
    out[5]=(uint8_t)x.spectrum_role;
    out[6]=(uint8_t)x.pc_role;
    put32(out+7,x.negotiated_capabilities);
    out[11]=(uint8_t)((x.spectrum_present?1:0) | (x.pc_present?2:0) |
                      (x.spectrum_confirmed?4:0) | (x.pc_confirmed?8:0));
    return 12;
}
}

struct Project131BridgeRuntime {
    BridgeMemory memory;
    IsaBridgeDevice isa;
    SessionNegotiator session;
    uint32_t observed_mailbox_reset;
    explicit Project131BridgeRuntime(uint32_t base)
        : memory(), isa(memory,base,ISA_BRIDGE_DEFAULT_APERTURE_SIZE,0), session(), observed_mailbox_reset(0) {
        Hello pc;
        pc.endpoint_id=ENDPOINT_ID_PC; pc.protocol_major=1; pc.protocol_minor=0;
        pc.capabilities=0x0f; pc.requested_role=ROLE_PEER;
        session.publish_hello(ENDPOINT_PC,pc);
    }
};
static Project131BridgeRuntime *g_active_runtime=0;

extern "C" {
void *p131_bridge_runtime_create(uint32_t base) {
    try {
        Project131BridgeRuntime *r=new(std::nothrow) Project131BridgeRuntime(base);
        if (!r) return 0;
        if (!r->isa.configured()) { delete r; return 0; }
        g_active_runtime=r; return r;
    } catch (...) { return 0; }
}
void p131_bridge_runtime_destroy(void *opaque) {
    Project131BridgeRuntime *r=(Project131BridgeRuntime *)opaque;
    if (g_active_runtime==r) g_active_runtime=0;
    delete r;
}
uint8_t p131_bridge_runtime_read_io(void *o,uint8_t off) {
    return o ? ((Project131BridgeRuntime *)o)->isa.read_io(off) : 0xff;
}
void p131_bridge_runtime_write_io(void *o,uint8_t off,uint8_t v) {
    if(o) ((Project131BridgeRuntime *)o)->isa.write_io(off,v);
}
uint8_t p131_bridge_runtime_read_memory8(void *o,uint32_t a) {
    uint8_t v=0xff; if(!o || !((Project131BridgeRuntime *)o)->isa.read_memory(a,&v,1)) return 0xff; return v;
}
uint16_t p131_bridge_runtime_read_memory16(void *o,uint32_t a) {
    uint8_t b[2]={0xff,0xff}; if(!o || !((Project131BridgeRuntime *)o)->isa.read_memory(a,b,2)) return 0xffff;
    return (uint16_t)(b[0]|((uint16_t)b[1]<<8));
}
uint32_t p131_bridge_runtime_read_memory32(void *o,uint32_t a) {
    uint8_t b[4]={0xff,0xff,0xff,0xff}; if(!o || !((Project131BridgeRuntime *)o)->isa.read_memory(a,b,4)) return 0xffffffffU;
    return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
void p131_bridge_runtime_write_memory8(void *o,uint32_t a,uint8_t v) { if(o) ((Project131BridgeRuntime *)o)->isa.write_memory(a,&v,1); }
void p131_bridge_runtime_write_memory16(void *o,uint32_t a,uint16_t v) {
    uint8_t b[2]={(uint8_t)v,(uint8_t)(v>>8)}; if(o) ((Project131BridgeRuntime *)o)->isa.write_memory(a,b,2);
}
void p131_bridge_runtime_write_memory32(void *o,uint32_t a,uint32_t v) {
    uint8_t b[4]={(uint8_t)v,(uint8_t)(v>>8),(uint8_t)(v>>16),(uint8_t)(v>>24)};
    if(o) ((Project131BridgeRuntime *)o)->isa.write_memory(a,b,4);
}
void p131_bridge_runtime_service(void) {
    if(!g_active_runtime) return;
    const uint32_t reset_generation=g_active_runtime->isa.mailbox_reset_generation();
    if(reset_generation!=g_active_runtime->observed_mailbox_reset) {
        g_active_runtime->observed_mailbox_reset=reset_generation;
        g_active_runtime->session.disconnect(ENDPOINT_PC);
        return;
    }
    uint8_t op=0,seq=0,payload[256],response[256]; uint32_t n=0; uint16_t rn=0;
    if(!g_active_runtime->isa.take_command(op,seq,payload,sizeof(payload),n)) return;
    uint8_t result=0;
    switch(op) {
    case 0x20: case 0x21:
        result=(uint8_t)transfer_block(g_active_runtime->memory,
            g_active_runtime->session,ENDPOINT_PC,op,payload,(uint16_t)n,
            response,&rn);
        break;
    case 0x30: result=(uint8_t)publish_hello(g_active_runtime->session,ENDPOINT_PC,payload,(uint16_t)n); break;
    case 0x31: result=(uint8_t)confirm(g_active_runtime->session,ENDPOINT_PC,payload,(uint16_t)n); break;
    case 0x32:
        if(n!=0) result=0x02;
        else rn=write_status(g_active_runtime->session,response);
        break;
    default: result=0x01; break;
    }
    g_active_runtime->isa.complete_command(seq,result,response,rn);
}
int p131_bridge_runtime_ipc_command(uint8_t op,const uint8_t *q,uint16_t n,uint8_t *out,uint16_t *outn) {
    if (!outn)
        return 0x08;
    *outn = 0;
    if(!g_active_runtime) return 0x04;
    if((!q && n != 0) || !out) return 0x02;
    Project131BridgeRuntime &r=*g_active_runtime;
    if(op==0x20 || op==0x21)
        return transfer_block(r.memory,r.session,ENDPOINT_SPECTRUM,op,q,n,out,outn);
    switch(op) {
    case 0x30: return publish_hello(r.session,ENDPOINT_SPECTRUM,q,n);
    case 0x31: return confirm(r.session,ENDPOINT_SPECTRUM,q,n);
    case 0x32:
        if(n!=0) return 0x02;
        *outn=write_status(r.session,out); return 0;
    case 0x33:
        if(n!=0) return 0x02;
        r.session.disconnect(ENDPOINT_SPECTRUM); return 0;
    default: return 0x01;
    }
}
}
