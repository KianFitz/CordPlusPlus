#ifndef CORDPP_PERMISSIONS_H
#define CORDPP_PERMISSIONS_H

#include "Common.h"
#include "FlagUtils.h"

namespace cordpp
{
    enum class Permissions : uint64
    {
        CreateInvite = 0x0001,
        KickMembers = 0x0002,
        BanMembers = 0x0004,
        Administrator = 0x0008,
        ManageChannels = 0x0010,
        ManageGuild = 0x0020,
        AddReactions = 0x0040,
        ViewAuditLog = 0x0080,
        PrioritySpeaker = 0x0100,
        ViewChannel = 0x0000000000000400,
        SendMessages = 0x0000000000000800
    };

    template<>
    struct FlagsEnableBitmaskOperators<Permissions> {
        static constexpr bool enable_bitmask = true;
    };
}

#endif