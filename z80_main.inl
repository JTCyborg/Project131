#include "vga_adapter.h"
#include "divmmc.h"

// Source of the most recent xm() read; consumed immediately after opcode fetch.
static int divmmc_last_fetch_source = 0; // 0=base RAM, 1=DivMMC, 2=VGA
static bool divmmc_post_partition_trace = false;
static bool divmmc_post_partition_trace_started = false;
static unsigned divmmc_post_partition_trace_count = 0;
static unsigned divmmc_post_partition_trace_interrupt_count = 0;

// Bounded instruction history around DivMMC automap exits.
struct divmmc_instruction_record {
   unsigned pc, next_pc;
   unsigned char opcode, source;
   unsigned char a0, f0, a1, f1;
   unsigned bc0, de0, hl0, sp0;
   unsigned bc1, de1, hl1, sp1;
};
static divmmc_instruction_record divmmc_history[32];
static unsigned divmmc_history_pos = 0;
static unsigned divmmc_history_count = 0;

static unsigned divmmc_history_dump_count = 0;
static bool divmmc_device_error_context_dumped = false;
static bool divmmc_post_unmap_trace = false;
static unsigned divmmc_post_unmap_trace_count = 0;


// Адрес может превышать 0xFFFF
// (чтобы в каждой команде работы с регистрами не делать &= 0xFFFF)
u8 xm(unsigned addr)
{
   addr &= 0xFFFF;
   unsigned char overlay_value;
   divmmc_last_fetch_source = 0;
   if (isa_vga_adapter_mem_read(addr, overlay_value)) {
       divmmc_last_fetch_source = 2;
       return overlay_value;
   }

   // Read the underlying machine memory first, then let DivMMC override the
   // returned byte. This mirrors ZEsarUX diviface_peek_byte(): it calls the
   // previous memory handler before substituting the DivMMC ROM/SRAM byte.
   u8 value;
#ifdef MOD_GSZ80
   if (temp.gsdmaon && ((addr & 0xc000)==0) && (bankr[0] >= ROM_BASE_M))
    {
     value = GSRAM_M[(temp.gsdmaaddr-1) & 0x1FFFFF];
     temp.gsdmaaddr++;
     temp.gsdmaaddr &= 0x1FFFFF;
     z80gs::flush_gs_z80();
    }
   else
#endif
   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0))
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       value = fontatm2[idx];
   }
   else
   {
       value = *am_r(addr);
   }

   // Keep only a few samples; the bank transition itself is traced in set_banks().
   static unsigned divmmc_vector_read_samples = 0;
   if (divmmc_vector_read_samples < 12 && cpu.pc <= 0x0013 && addr <= 0x0012) {
      ++divmmc_vector_read_samples;
      printf("[DIVMMC] BASE-ROM-VECTOR-READ PC=%04X ADDR=%04X VALUE=%02X BANKR0=%p SOURCE=BASE\n",
         cpu.pc & 0xFFFF, addr & 0xFFFF, value, (void*)bankr[0]);
   }

   if (divmmc_mem_read(addr, overlay_value)) {
       divmmc_last_fetch_source = 1;
       return overlay_value;
   }
   return value;
}

unsigned char rm(unsigned addr)
{
   addr &= 0xFFFF;

#ifdef Z80_DBG
   unsigned char *membit = membits + (addr & 0xFFFF);
   *membit |= MEMBITS_R;
   dbgbreak |= (*membit & MEMBITS_BPR);
   cpu.dbgbreak |= (*membit & MEMBITS_BPR);
#endif

   unsigned char value = xm(addr);
   unsigned pc = cpu.pc & 0xFFFF;
   // Trace the actual MBR partition-table fields, its signature and the
   // ESXDOS scratch buffer while the ROM performs its partition lookup.
   if (pc >= 0x0900 && pc <= 0x0C50 &&
       (((addr >= 0x3FBE && addr <= 0x3FCF) ||
         addr == 0x3FFE || addr == 0x3FFF) ||
        (addr >= 0x50E0 && addr <= 0x50FF))) {
      static unsigned divmmc_partition_check_read_count = 0;
      if (divmmc_partition_check_read_count < 256) {
         unsigned slot = (addr >> 14) & 3;
         unsigned char *mapped = am_r(addr);
         printf("[DIVMMC] PARTITION-CHECK-READ n=%u PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKR=%p PHYS=%p\n",
            divmmc_partition_check_read_count++, pc, addr, value,
            cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
            cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
            (void*)bankr[slot], (void*)mapped);
      }
      // Start tracing on the first real MBR signature/partition-entry read.
      // This avoids relying on a guessed ESXDOS ROM address or RAM write.
      if (!divmmc_post_partition_trace_started &&
          (addr == 0x3FFE || addr == 0x3FFF ||
           (addr >= 0x3FBE && addr <= 0x3FCF))) {
         divmmc_post_partition_trace_started = true;
         divmmc_post_partition_trace = true;
         divmmc_post_partition_trace_count = 0;
         printf("[DIVMMC] POST-PARTITION-TRACE-BEGIN TRIGGER=MBR-READ PC=%04X ADDR=%04X VALUE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\\n",
            pc, addr, value, cpu.a, cpu.f, cpu.bc & 0xFFFF,
            cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
      }
   }
   return value;
}

// Àäðåñ ìîæåò ïðåâûøàòü 0xFFFF
// (÷òîáû â êàæäîé êîìàíäå ðàáîòû ñ ðåãèñòðàìè íå äåëàòü &= 0xFFFF)
void wm(unsigned addr, unsigned char val)
{
   addr &= 0xFFFF;
#ifdef Z80_DBG
   unsigned char *membit = membits + (addr & 0xFFFF);
   *membit |= MEMBITS_W;
   dbgbreak |= (*membit & MEMBITS_BPW);
   cpu.dbgbreak |= (*membit & MEMBITS_BPW);
#endif
   if (isa_vga_adapter_mem_write(addr, val)) return;
   // ZEsarUX DiviFace writes its internal ROM/RAM overlay and then invokes
   // the previous memory writer as well. The ZX bus /WR cycle is not consumed
   // by the DivMMC SRAM, so the underlying Spectrum RAM sees the same write.
   // Keep the DivMMC callback for its internal storage side effect, but do
   // not suppress the host-memory write when it reports an active overlay.
   (void)divmmc_mem_write(addr, val);
#ifdef MOD_GSZ80
   if (temp.gsdmaon && ((addr & 0xc000)==0) && (bankr[0] >= ROM_BASE_M))
    {
     GSRAM_M[temp.gsdmaaddr] = val;
     temp.gsdmaaddr++;
     temp.gsdmaaddr &= 0x1FFFFF;
     z80gs::flush_gs_z80();
    }
#endif
#ifdef MOD_VID_VD
   if (comp.vdbase && (unsigned)((addr & 0xFFFF) - 0x4000) < 0x1800)
   {
       comp.vdbase[addr & 0x1FFF] = val;
       return;
   }
#endif
   if((conf.mem_model == MM_ATM3) && (comp.pBF & 4) && ((addr & 0xF800) == 0))
   {
       unsigned idx = (addr >> 3) | ((addr & 7) << 8);
       fontatm2[idx] = val;
       update_screen();
       return;
   }
   unsigned char *a = bankw[(addr >> 14) & 3];
#ifndef TRASH_PAGE
   if (!a)
       return;
#endif
   a += (addr & (PAGE-1));
   if ((cpu.pc & 0xFFFF) >= 0x0900 && (cpu.pc & 0xFFFF) <= 0x0BFF &&
       addr >= 0x50D0 && addr <= 0x5110) {
      static unsigned divmmc_partition_lookup_atm_writes = 0;
      if (divmmc_partition_lookup_atm_writes < 128) {
         printf("[DIVMMC] PARTITION-LOOKUP-WRITE n=%u PC=%04X ADDR=%04X OLD=%02X NEW=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANKW=%p PHYS=%p\n",
            divmmc_partition_lookup_atm_writes++, cpu.pc & 0xFFFF, addr,
            *a, val, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
            cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
            (void*)bankw[(addr >> 14) & 3], (void*)a);
      }
      if (!divmmc_post_partition_trace_started && !divmmc_post_partition_trace && (cpu.pc & 0xFFFF) == 0x0BBD) {
         divmmc_post_partition_trace_started = true;
         divmmc_post_partition_trace = true;
         divmmc_post_partition_trace_count = 0;
         printf("[DIVMMC] POST-PARTITION-TRACE-BEGIN PC=%04X OPCODE=%02X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
            cpu.pc & 0xFFFF, rm(cpu.pc), cpu.a, cpu.f,
            cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
      }
   }
   if ((unsigned)(a - temp.base_2) < 0x1B00)
   {
      if (*a == val)
          return;
      update_screen();
   }
   *a = val;
}

Z80INLINE unsigned char m1_cycle(Z80 *cpu)
{
   if ((conf.mem_model == MM_PENTAGON) &&
       ((comp.pEFF7 & (EFF7_CMOS | EFF7_4BPP)) == (EFF7_CMOS | EFF7_4BPP)))
       temp.offset_vscroll++;
   if ((conf.mem_model == MM_PENTAGON) &&
      ((comp.pEFF7 & (EFF7_384 | EFF7_4BPP)) == (EFF7_384 | EFF7_4BPP)))
       temp.offset_hscroll++;
   const unsigned fetch_address = cpu->pc & 0xFFFF;
   divmmc_m1_pre_fetch(fetch_address);
   cpu->r_low++;
   cpu->t += 4;
   unsigned char opcode = xm(cpu->pc++);
   // Preserve and report the actual M1 opcode-fetch bus transaction.
   if ((fetch_address >= 0x3D80 && fetch_address <= 0x3D90) ||
       fetch_address == 0x0010) {
      static unsigned divmmc_entry_m1_samples = 0;
      if (divmmc_entry_m1_samples < 512) {
         printf("[DIVMMC] ENTRY-M1-FETCH PC=%04X OP=%02X SRC=%s MAPPED=%d NEXT-PC=%04X\n",
            fetch_address, opcode,
            divmmc_last_fetch_source == 1 ? "DIVMMC" :
               (divmmc_last_fetch_source == 2 ? "VGA" : "BASE"),
            divmmc_enabled() ? 1 : 0, cpu->pc & 0xFFFF);
         ++divmmc_entry_m1_samples;
      }
   }
   divmmc_m1_post_fetch();
   return opcode;
}

//#include "z80/cmd.cpp"

void Z80FAST step()
{
   if (comp.flags & CF_SETDOSROM)
   {
      if (cpu.pch == 0x3D)
      {
           comp.flags |= CF_TRDOS;
           set_banks();
      }
   }
   else if (comp.flags & CF_LEAVEDOSADR)
   {
      if (cpu.pch & 0xC0) // PC > 3FFF closes TR-DOS
      {
         close_dos: comp.flags &= ~CF_TRDOS;
         set_banks();
      }
      if (conf.trdos_traps)
          comp.wd.trdos_traps();
   }
   else if (comp.flags & CF_LEAVEDOSRAM)
   {
      // executing RAM closes TR-DOS
      if (bankr[(cpu.pc >> 14) & 3] < RAM_BASE_M+PAGE*MAX_RAM_PAGES)
          goto close_dos;
      if (conf.trdos_traps)
          comp.wd.trdos_traps();
   }

   if (conf.tape_traps && (cpu.pc & 0xFFFF) == 0x056B)
       tape_traps();

   if (!comp.tape.stopped && !conf.sound.enabled)
       fast_tape();

//todo if(comp.turbo)cpu.t-=tbias[cpu.dt]
   if (cpu.pch & temp.evenM1_C0)
       cpu.t += (cpu.t & 1);
//~todo
//[vv]   unsigned oldt=cpu.t; //0.37
   unsigned instruction_pc = cpu.pc & 0xFFFF;
   static unsigned divmmc_rom_pc_trace_remaining = 0;
   if (conf.mem_model == MM_PENTAGON && divmmc_enabled() &&
       instruction_pc == 0x60FE && divmmc_rom_pc_trace_remaining == 0)
       divmmc_rom_pc_trace_remaining = 64;
   const bool trace_rom_pc = divmmc_rom_pc_trace_remaining != 0;
   unsigned char* const trace_bank0_before = trace_rom_pc ? bankr[0] : 0;
   if (trace_rom_pc) {
       printf("[DIVMMC] ROM-PC-TRACE STEP-BEGIN PC=%04X BANK0=%p AUTOMAP=%d\n",
           instruction_pc, (void*)trace_bank0_before, divmmc_enabled() ? 1 : 0);
       if (instruction_pc == 0x0000)
           printf("[DIVMMC] ROM-PC-TRACE PC-RESET-OBSERVED A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X BANK0=%p\n",
               cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
               cpu.hl & 0xFFFF, cpu.sp & 0xFFFF, (void*)bankr[0]);
   }
   unsigned char opcode = m1_cycle(&cpu);
   const unsigned char instruction_source = (unsigned char)divmmc_last_fetch_source;
   if (trace_rom_pc)
       printf("[DIVMMC] ROM-PC-TRACE M1-DONE FETCH-PC=%04X OP=%02X SRC=%s PC-AFTER-M1=%04X BANK0=%p AUTOMAP=%d\n",
           instruction_pc, opcode,
           instruction_source == 1 ? "DIVMMC" : (instruction_source == 2 ? "VGA" : "BASE"),
           cpu.pc & 0xFFFF, (void*)bankr[0], divmmc_enabled() ? 1 : 0);
   const unsigned trace_a = cpu.a, trace_f = cpu.f;
   const unsigned trace_bc = cpu.bc & 0xFFFF, trace_de = cpu.de & 0xFFFF;
   const unsigned trace_hl = cpu.hl & 0xFFFF, trace_sp = cpu.sp & 0xFFFF;
   (normal_opcode[opcode])(&cpu);
   if (trace_rom_pc) {
       printf("[DIVMMC] ROM-PC-TRACE INSN-DONE FETCH-PC=%04X OP=%02X PC-AFTER-INSN=%04X BANK0=%p AUTOMAP=%d\n",
           instruction_pc, opcode, cpu.pc & 0xFFFF, (void*)bankr[0],
           divmmc_enabled() ? 1 : 0);
       --divmmc_rom_pc_trace_remaining;
       if ((cpu.pc & 0xFFFF) == 0x0000)
           printf("[DIVMMC] ROM-PC-TRACE PC-BECAME-ZERO AFTER=%04X OP=%02X BANK0=%p\n",
               instruction_pc, opcode, (void*)bankr[0]);
   }

   // Save every executed instruction in a 32-entry ring. When the M1
   // fetch at 1FF8-1FFF unmaps DivMMC, print the history after that
   // instruction has executed, so the trace includes its real outcome.
   {
       divmmc_instruction_record& r = divmmc_history[divmmc_history_pos];
       r.pc = instruction_pc;
       r.next_pc = cpu.pc & 0xFFFF;
       r.opcode = opcode;
       r.source = instruction_source;
       r.a0 = (unsigned char)trace_a; r.f0 = (unsigned char)trace_f;
       r.a1 = cpu.a; r.f1 = cpu.f;
       r.bc0 = trace_bc; r.de0 = trace_de; r.hl0 = trace_hl; r.sp0 = trace_sp;
       r.bc1 = cpu.bc & 0xFFFF; r.de1 = cpu.de & 0xFFFF;
       r.hl1 = cpu.hl & 0xFFFF; r.sp1 = cpu.sp & 0xFFFF;
       divmmc_history_pos = (divmmc_history_pos + 1) & 31;
       if (divmmc_history_count < 32) ++divmmc_history_count;
   }
   // Capture execution immediately AFTER the first automap exit.
   // The pre-exit ring alone cannot show where the RET at 1FFA goes next.
   if (divmmc_post_unmap_trace && divmmc_post_unmap_trace_count < 64) {
       const unsigned post_unmap_slot = (instruction_pc >> 14) & 3;
       unsigned char *post_unmap_map = am_r(instruction_pc);
       unsigned char *post_unmap_bank = bankr[post_unmap_slot];
       const unsigned post_unmap_base_value = post_unmap_map ? *post_unmap_map : 0x100;
       printf("[DIVMMC] POST-UNMAP-INSN n=%u PC=%04X OP=%02X SRC=%s NEXT=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X STACK=%02X%02X BANKR=%p MAP=%p BASE=%02X\n",
           divmmc_post_unmap_trace_count++, instruction_pc, opcode,
           instruction_source == 1 ? "DIVMMC" : (instruction_source == 2 ? "VGA" : "RAM"),
           cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF,
           cpu.hl & 0xFFFF, cpu.sp & 0xFFFF, rm(cpu.sp + 1), rm(cpu.sp),
           (void*)post_unmap_bank, (void*)post_unmap_map, post_unmap_base_value);
       if (divmmc_post_unmap_trace_count == 64) {
           divmmc_post_unmap_trace = false;
           printf("[DIVMMC] POST-UNMAP-END\n");
       }
   }

   // 0196 is a generic ROM string-output helper, not a unique error path.
   // Record each call's caller state and the actual string addressed by HL.
   if (instruction_pc == 0x0196 && opcode == 0xCD) {
       static unsigned divmmc_string_call_count = 0;
       if (divmmc_string_call_count < 16) {
           static const char* source_name[] = { "BASE", "DIVMMC", "VGA" };
           unsigned call_no = divmmc_string_call_count++;
           printf("[DIVMMC] STRING-CALL-BEGIN n=%u PC=%04X NEXT=%04X HL=%04X SP=%04X\\n",
               call_no, instruction_pc, cpu.pc & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
           unsigned first = (divmmc_history_pos + 32 - divmmc_history_count) & 31;
           for (unsigned i = 0; i < divmmc_history_count; ++i) {
               const divmmc_instruction_record& r = divmmc_history[(first + i) & 31];
               const char* src = r.source < 3 ? source_name[r.source] : "UNKNOWN";
               printf("[DIVMMC] STRCTX n=%u PC=%04X OP=%02X SRC=%s NEXT=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X -> A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\\n",
                   i, r.pc, r.opcode, src, r.next_pc,
                   r.a0, r.f0, r.bc0, r.de0, r.hl0, r.sp0,
                   r.a1, r.f1, r.bc1, r.de1, r.hl1, r.sp1);
           }
           printf("[DIVMMC] STRING-DATA");
           for (unsigned i = 0; i < 48; ++i) {
               unsigned char ch = rm((cpu.hl + i) & 0xFFFF);
               printf(" %02X", ch);
               if (ch == 0) break;
           }
           printf("\\n[DIVMMC] STRING-CALL-END n=%u\\n", call_no);
       }
   }

   if (divmmc_take_history_dump_request() && divmmc_history_dump_count < 16) {
       static const char* source_name[] = { "RAM", "DIVMMC", "VGA" };
       printf("[DIVMMC] AUTOMAP-EXIT-HISTORY-BEGIN dump=%u count=%u\n",
           divmmc_history_dump_count, divmmc_history_count);
       unsigned first = (divmmc_history_pos + 32 - divmmc_history_count) & 31;
       for (unsigned i = 0; i < divmmc_history_count; ++i) {
           const divmmc_instruction_record& r = divmmc_history[(first + i) & 31];
           const char* src = r.source < 3 ? source_name[r.source] : "UNKNOWN";
           printf("[DIVMMC] HIST n=%u PC=%04X OP=%02X SRC=%s NEXT=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X -> A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
               i, r.pc, r.opcode, src, r.next_pc,
               r.a0, r.f0, r.bc0, r.de0, r.hl0, r.sp0,
               r.a1, r.f1, r.bc1, r.de1, r.hl1, r.sp1);
       }
       printf("[DIVMMC] AUTOMAP-EXIT-HISTORY-END dump=%u\n", divmmc_history_dump_count);
       if (divmmc_history_dump_count == 0) {
           divmmc_post_unmap_trace = true;
           divmmc_post_unmap_trace_count = 0;
       }
       ++divmmc_history_dump_count;

   }

   // MBR fields are read through xm()/divmmc_mem_read(), not necessarily rm().
   // Arm the instruction trace immediately after the CPU instruction that consumed
   // the first partition-table byte.
   if (!divmmc_post_partition_trace_started && divmmc_take_mbr_field_trace_trigger()) {
       divmmc_post_partition_trace_started = true;
       divmmc_post_partition_trace = true;
       divmmc_post_partition_trace_count = 0;
       printf("[DIVMMC] POST-PARTITION-TRACE-BEGIN TRIGGER=DIVMMC-MBR-FIELD PC=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
           cpu.pc & 0xFFFF, cpu.a, cpu.f, cpu.bc & 0xFFFF,
           cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
   }
   if (divmmc_post_partition_trace) {
       const unsigned next_pc = cpu.pc & 0xFFFF;
       const bool entered_high_ram =
           (next_pc >= 0xC000 && next_pc <= 0xDFFF) &&
           !(instruction_pc >= 0xC000 && instruction_pc <= 0xDFFF);
       if (entered_high_ram) {
           const unsigned op1 = rm((instruction_pc + 1) & 0xFFFF);
           const unsigned op2 = rm((instruction_pc + 2) & 0xFFFF);
           printf("[DIVMMC] FIRST-HIGH-RAM-ENTRY FROM=%04X OP=%02X OPERANDS=%02X,%02X SRC=%s TO=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X -> A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X STACK=%02X%02X\n",
               instruction_pc, opcode, op1, op2,
               instruction_source == 1 ? "DIVMMC" : (instruction_source == 2 ? "VGA" : "BASE"),
               next_pc, trace_a, trace_f, trace_bc, trace_de, trace_hl, trace_sp,
               cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF,
               rm((cpu.sp + 1) & 0xFFFF), rm(cpu.sp & 0xFFFF));
           divmmc_post_partition_trace = false;
       } else if (divmmc_post_partition_trace_count < 4096) {
           printf("[DIVMMC] POST-PARTITION-INSN n=%u PC=%04X OP=%02X SRC=%s NEXT=%04X A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X -> A=%02X F=%02X BC=%04X DE=%04X HL=%04X SP=%04X\n",
               divmmc_post_partition_trace_count++, instruction_pc, opcode,
               instruction_source == 1 ? "DIVMMC" : (instruction_source == 2 ? "VGA" : "BASE"),
               next_pc, trace_a, trace_f, trace_bc, trace_de, trace_hl, trace_sp,
               cpu.a, cpu.f, cpu.bc & 0xFFFF, cpu.de & 0xFFFF, cpu.hl & 0xFFFF, cpu.sp & 0xFFFF);
       } else {
           divmmc_post_partition_trace = false;
           printf("[DIVMMC] POST-PARTITION-TRACE-LIMIT\n");
       }
   }
   if (conf.mem_model == MM_ATM710 && instruction_pc == 0x0110 && opcode == 0xCD) {
       printf("[DIVMMC] BOOT-CALL-STATE TARGET=%04X SP=%04X RETURN=0113 STACK_LO=%02X STACK_HI=%02X\n",
           cpu.pc & 0xFFFF, cpu.sp & 0xFFFF,
           rm(cpu.sp), rm((cpu.sp + 1) & 0xFFFF));
   }

/* [vv]
//todo if(comp.turbo)cpu.t-=tbias[cpu.t-oldt]
   if( ((conf.mem_model == MM_PENTAGON) && ((comp.pEFF7 & EFF7_GIGASCREEN)==0)) ||
       ((conf.mem_model == MM_ATM710) && (comp.pFF77 & 8)))
       cpu.t -= (cpu.t-oldt) >> 1; //0.37
//~todo
*/
#ifdef Z80_DBG
   if ((comp.flags & CF_PROFROM) && ((membits[0x100] | membits[0x104] | membits[0x108] | membits[0x10C]) & MEMBITS_R))
   {
      if (membits[0x100] & MEMBITS_R)
          set_scorp_profrom(0);
      if (membits[0x104] & MEMBITS_R)
          set_scorp_profrom(1);
      if (membits[0x108] & MEMBITS_R)
          set_scorp_profrom(2);
      if (membits[0x10C] & MEMBITS_R)
          set_scorp_profrom(3);
   }
#endif
   // Advance the DivMMC CPLD's SPI process once per emulated Z80 T-state.
   divmmc_spi_advance_time((unsigned long long)comp.t_states + cpu.t);
}

void z80loop()
{
   cpu.haltpos = 0;

   cpu.int_pend = true;
   // INT check separated from main Z80 loop to improve emulation speed
   while (cpu.t < conf.intlen)
   {
      if(conf.mem_model == MM_ATM3 && nmi_pending)
      {
          nmi_pending = 0;
          cpu.nmi_in_progress = true;
          set_banks();
          m_nmi(RM_NOCHANGE);
          continue;
      }

      if (cpu.int_pend && cpu.iff1 && cpu.t != cpu.eipos && // int enabled in CPU not issued after EI
           !((conf.mem_model == MM_ATM710 || conf.mem_model == MM_ATM3) && !(comp.pFF77 & 0x20))) // int enabled by ATM hardware
      {
         unsigned char int_vector = cpu.IntVec();
         if (divmmc_post_partition_trace_started && divmmc_post_partition_trace_interrupt_count < 128) {
            printf("[DIVMMC] POST-PARTITION-INT n=%u PC=%04X SP=%04X IFF1=%u EIPOS=%08X T=%08X VECTOR=%02X ATM_FF77=%02X\n",
               divmmc_post_partition_trace_interrupt_count++, cpu.pc & 0xFFFF,
               cpu.sp & 0xFFFF, cpu.iff1 ? 1 : 0, cpu.eipos, cpu.t,
               int_vector, comp.pFF77);
         }
         handle_int(&cpu, int_vector); // Начало обработки int (запись в стек адреса возврата и т.п.)
      }
#ifdef Z80_DBG
      debug_events(&cpu);
#endif
      step();

      if (!cpu.int_pend)
          break;
/*
      if (cpu.halted)
          break;
*/
   }
   cpu.int_pend = false;
   cpu.eipos = -1U;

   while (cpu.t < conf.frame)
   {
#ifdef Z80_DBG
      debug_events(&cpu);
#endif
/*
      if (cpu.halted)
      {
         //cpu.t += 4, cpu.r = (cpu.r & 0x80) + ((cpu.r+1) & 0x7F); continue;
         unsigned st = (conf.frame-cpu.t-1)/4+1;
         cpu.t += 4*st;
         cpu.r_low += st;
         break;
      }
*/
      step();

      if(comp.pBE)
      {
          if(comp.pBE == 1)
          {
              cpu.nmi_in_progress = false;
              set_banks();
          }
          comp.pBE--;
      }

      if(nmi_pending)
      {
         if((conf.mem_model == MM_PROFSCORP || conf.mem_model == MM_SCORP))
         {
             nmi_pending--;
             if(cpu.pc >= 0x4000)
             {
    //             printf("pc=%x\n", cpu.pc);
                 ::m_nmi(RM_DOS);
                 nmi_pending = 0;
             }
         }
      }
   }
}
