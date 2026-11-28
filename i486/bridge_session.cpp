#include "bridge_session.h"

namespace i486
{
namespace bridge
{
SessionNegotiator::SessionNegotiator()
    : state_(SESSION_DETACHED), generation_(1), capabilities_(0)
{
    present_[0] = present_[1] = false;
    confirmed_[0] = confirmed_[1] = false;
    assigned_[0] = assigned_[1] = ROLE_PEER;
    hello_[0].endpoint_id = hello_[1].endpoint_id = 0;
    hello_[0].protocol_major = hello_[1].protocol_major = 0;
    hello_[0].protocol_minor = hello_[1].protocol_minor = 0;
    hello_[0].capabilities = hello_[1].capabilities = 0;
    hello_[0].requested_role = hello_[1].requested_role = ROLE_PEER;
}

bool SessionNegotiator::valid_endpoint(Endpoint endpoint)
{
    return endpoint == ENDPOINT_SPECTRUM || endpoint == ENDPOINT_PC;
}

uint16_t SessionNegotiator::expected_id(Endpoint endpoint)
{
    return endpoint == ENDPOINT_SPECTRUM
        ? ENDPOINT_ID_SPECTRUM : ENDPOINT_ID_PC;
}

bool SessionNegotiator::same_hello(const Hello &a, const Hello &b)
{
    return a.endpoint_id == b.endpoint_id &&
        a.protocol_major == b.protocol_major &&
        a.protocol_minor == b.protocol_minor &&
        a.capabilities == b.capabilities &&
        a.requested_role == b.requested_role;
}

void SessionNegotiator::advance_generation()
{
    ++generation_;
    if (generation_ == 0)
        generation_ = 1;
    confirmed_[0] = confirmed_[1] = false;
}

void SessionNegotiator::recompute()
{
    if (!present_[0] && !present_[1])
    {
        state_ = SESSION_DETACHED;
        capabilities_ = 0;
        return;
    }

    if (!present_[0] || !present_[1])
    {
        state_ = SESSION_WAIT_PEER;
        capabilities_ = 0;
        return;
    }

    capabilities_ = hello_[0].capabilities & hello_[1].capabilities;

    if (hello_[0].protocol_major != 1 ||
        hello_[1].protocol_major != 1 ||
        hello_[0].protocol_major != hello_[1].protocol_major)
    {
        state_ = SESSION_ROLE_CONFLICT;
        return;
    }

    const RequestedRole spectrum_request = hello_[0].requested_role;
    const RequestedRole pc_request = hello_[1].requested_role;

    if (spectrum_request == ROLE_PEER && pc_request == ROLE_PEER)
    {
        assigned_[0] = ROLE_PEER;
        assigned_[1] = ROLE_PEER;
    }
    else if (spectrum_request == ROLE_HOST && pc_request == ROLE_TARGET)
    {
        assigned_[0] = ROLE_HOST;
        assigned_[1] = ROLE_TARGET;
    }
    else if (spectrum_request == ROLE_TARGET && pc_request == ROLE_HOST)
    {
        assigned_[0] = ROLE_TARGET;
        assigned_[1] = ROLE_HOST;
    }
    else
    {
        state_ = SESSION_ROLE_CONFLICT;
        return;
    }

    state_ = SESSION_NEGOTIATING;
}

bool SessionNegotiator::publish_hello(Endpoint endpoint, const Hello &hello)
{
    if (!valid_endpoint(endpoint) ||
        hello.endpoint_id != expected_id(endpoint) ||
        hello.protocol_major != 1 ||
        (hello.requested_role != ROLE_HOST &&
         hello.requested_role != ROLE_TARGET &&
         hello.requested_role != ROLE_PEER))
        return false;

    const unsigned int index = (unsigned int)endpoint;
    if (present_[index] && same_hello(hello_[index], hello))
        return true;

    if (present_[index] || present_[1U - index])
        advance_generation();

    hello_[index] = hello;
    present_[index] = true;
    confirmed_[index] = false;
    recompute();
    return true;
}

bool SessionNegotiator::confirm_role(Endpoint endpoint, uint32_t generation,
                                     RequestedRole assigned_role)
{
    if (!valid_endpoint(endpoint) || generation != generation_ ||
        state_ != SESSION_NEGOTIATING)
        return false;

    const unsigned int index = (unsigned int)endpoint;
    if (!present_[index] || assigned_[index] != assigned_role)
        return false;

    confirmed_[index] = true;
    if (confirmed_[0] && confirmed_[1])
        state_ = SESSION_READY;
    return true;
}

void SessionNegotiator::disconnect(Endpoint endpoint)
{
    if (!valid_endpoint(endpoint))
        return;

    const unsigned int index = (unsigned int)endpoint;
    if (!present_[index])
        return;

    present_[index] = false;
    confirmed_[index] = false;
    advance_generation();
    recompute();
}

SessionSnapshot SessionNegotiator::snapshot() const
{
    SessionSnapshot result;
    result.state = state_;
    result.generation = generation_;
    result.spectrum_role = assigned_[0];
    result.pc_role = assigned_[1];
    result.negotiated_capabilities = capabilities_;
    result.spectrum_present = present_[0];
    result.pc_present = present_[1];
    result.spectrum_confirmed = confirmed_[0];
    result.pc_confirmed = confirmed_[1];
    return result;
}
}
}
