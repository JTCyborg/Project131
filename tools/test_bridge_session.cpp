#include "bridge_session.h"

#include <stdio.h>

using namespace i486::bridge;

static int failures = 0;
#define CHECK(expr) do { \
    if (!(expr)) { \
        printf("FAIL line %d: %s\n", __LINE__, #expr); \
        ++failures; \
    } \
} while (0)

static Hello make_hello(Endpoint endpoint, RequestedRole role,
                        uint32_t capabilities)
{
    Hello h;
    h.endpoint_id = endpoint == ENDPOINT_SPECTRUM
        ? ENDPOINT_ID_SPECTRUM : ENDPOINT_ID_PC;
    h.protocol_major = 1;
    h.protocol_minor = 0;
    h.capabilities = capabilities;
    h.requested_role = role;
    return h;
}

int main()
{
    SessionNegotiator session;
    SessionSnapshot s = session.snapshot();
    CHECK(s.state == SESSION_DETACHED);
    CHECK(s.generation != 0);

    const Hello spectrum = make_hello(ENDPOINT_SPECTRUM, ROLE_HOST, 0x07);
    const Hello pc = make_hello(ENDPOINT_PC, ROLE_TARGET, 0x03);

    // Spectrum may initialize first; it must not wait/block for the PC.
    CHECK(session.publish_hello(ENDPOINT_SPECTRUM, spectrum));
    s = session.snapshot();
    CHECK(s.state == SESSION_WAIT_PEER);
    CHECK(s.spectrum_present && !s.pc_present);

    CHECK(session.publish_hello(ENDPOINT_PC, pc));
    s = session.snapshot();
    CHECK(s.state == SESSION_NEGOTIATING);
    CHECK(s.spectrum_role == ROLE_HOST);
    CHECK(s.pc_role == ROLE_TARGET);
    CHECK(s.negotiated_capabilities == 0x03);
    const uint32_t generation = s.generation;

    // Ready is published only after both endpoints confirm the same session.
    CHECK(session.confirm_role(ENDPOINT_SPECTRUM, generation, ROLE_HOST));
    CHECK(session.snapshot().state == SESSION_NEGOTIATING);
    CHECK(session.confirm_role(ENDPOINT_PC, generation, ROLE_TARGET));
    CHECK(session.snapshot().state == SESSION_READY);

    // A duplicate HELLO does not tear down an established session.
    CHECK(session.publish_hello(ENDPOINT_PC, pc));
    CHECK(session.snapshot().state == SESSION_READY);

    // Disconnect advances generation and invalidates stale confirmations.
    session.disconnect(ENDPOINT_PC);
    s = session.snapshot();
    CHECK(s.state == SESSION_WAIT_PEER);
    CHECK(s.generation != generation);
    CHECK(!session.confirm_role(ENDPOINT_SPECTRUM, generation, ROLE_HOST));

    // Reverse startup order and symmetric PEER mode.
    SessionNegotiator reverse;
    const Hello peer_sp = make_hello(ENDPOINT_SPECTRUM, ROLE_PEER, 0x0F);
    const Hello peer_pc = make_hello(ENDPOINT_PC, ROLE_PEER, 0x07);
    CHECK(reverse.publish_hello(ENDPOINT_PC, peer_pc));
    CHECK(reverse.snapshot().state == SESSION_WAIT_PEER);
    CHECK(reverse.publish_hello(ENDPOINT_SPECTRUM, peer_sp));
    s = reverse.snapshot();
    CHECK(s.state == SESSION_NEGOTIATING);
    CHECK(s.spectrum_role == ROLE_PEER && s.pc_role == ROLE_PEER);
    CHECK(s.negotiated_capabilities == 0x07);

    // Conflicting exclusive requests must never be resolved by arrival order.
    SessionNegotiator conflict;
    CHECK(conflict.publish_hello(ENDPOINT_PC,
          make_hello(ENDPOINT_PC, ROLE_HOST, 1)));
    CHECK(conflict.publish_hello(ENDPOINT_SPECTRUM,
          make_hello(ENDPOINT_SPECTRUM, ROLE_HOST, 1)));
    CHECK(conflict.snapshot().state == SESSION_ROLE_CONFLICT);

    // Invalid endpoint identity is rejected; unsupported major version is represented as a session conflict.
    Hello invalid = make_hello(ENDPOINT_PC, ROLE_PEER, 1);
    invalid.endpoint_id = ENDPOINT_ID_SPECTRUM;
    CHECK(!conflict.publish_hello(ENDPOINT_PC, invalid));
    invalid = make_hello(ENDPOINT_PC, ROLE_PEER, 1);
    invalid.protocol_major = 2;
    CHECK(conflict.publish_hello(ENDPOINT_PC, invalid));
    CHECK(conflict.snapshot().state == SESSION_ROLE_CONFLICT);

    if (failures)
    {
        printf("Bridge session tests: %d failure(s)\n", failures);
        return 1;
    }

    puts("Bridge session tests: PASS");
    return 0;
}
