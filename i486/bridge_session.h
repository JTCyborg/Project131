#pragma once

#include <stdint.h>

namespace i486
{
namespace bridge
{
    enum Endpoint
    {
        ENDPOINT_SPECTRUM = 0,
        ENDPOINT_PC = 1
    };

    enum EndpointId
    {
        ENDPOINT_ID_SPECTRUM = 0x5350,
        ENDPOINT_ID_PC = 0x5043
    };

    enum RequestedRole
    {
        ROLE_HOST = 1,
        ROLE_TARGET = 2,
        ROLE_PEER = 3
    };

    enum SessionState
    {
        SESSION_DETACHED = 0,
        SESSION_WAIT_PEER = 1,
        SESSION_NEGOTIATING = 2,
        SESSION_READY = 3,
        SESSION_ROLE_CONFLICT = 4
    };

    struct Hello
    {
        uint16_t endpoint_id;
        uint8_t protocol_major;
        uint8_t protocol_minor;
        uint32_t capabilities;
        RequestedRole requested_role;
    };

    struct SessionSnapshot
    {
        SessionState state;
        uint32_t generation;
        RequestedRole spectrum_role;
        RequestedRole pc_role;
        uint32_t negotiated_capabilities;
        bool spectrum_present;
        bool pc_present;
        bool spectrum_confirmed;
        bool pc_confirmed;
    };

    // Symmetric two-endpoint handshake. Neither endpoint wins based on
    // arrival order. Only HOST/TARGET pairs or PEER/PEER are compatible.
    class SessionNegotiator
    {
    public:
        SessionNegotiator();

        bool publish_hello(Endpoint endpoint, const Hello &hello);
        bool confirm_role(Endpoint endpoint, uint32_t generation,
                          RequestedRole assigned_role);
        void disconnect(Endpoint endpoint);
        SessionSnapshot snapshot() const;

    private:
        bool present_[2];
        bool confirmed_[2];
        Hello hello_[2];
        RequestedRole assigned_[2];
        SessionState state_;
        uint32_t generation_;
        uint32_t capabilities_;

        static bool valid_endpoint(Endpoint endpoint);
        static bool same_hello(const Hello &a, const Hello &b);
        static uint16_t expected_id(Endpoint endpoint);
        void advance_generation();
        void recompute();
    };
}
}
