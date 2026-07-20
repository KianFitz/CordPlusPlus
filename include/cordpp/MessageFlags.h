#ifndef CORDPP_MESSAGEFLAGS_H
#define CORDPP_MESSAGEFLAGS_H

#include "Common.h"
#include "FlagUtils.h"

namespace cordpp
{
    enum class MessageFlags : uint32
    {
        Crossposted = 1u << 0,
        IsCrosspost = 1u << 1,
        SuppressEmbeds = 1u << 2,
        SourceMessageDeleted = 1u << 3,
        Urgent = 1u << 4,
        HasThread = 1u << 5,
        Ephemeral = 1u << 6,
        Loading = 1u << 7,
        FailedToMentionSomeRolesInThread = 1u << 8,
        SuppressNotifications = 1u << 12,
        IsVoiceMessage = 1u << 13,
        HasSnapshot = 1u << 14,
        IsComponentsV2 = 1u << 15
    };

    template<>
    struct FlagsEnableBitmaskOperators<MessageFlags> {
        static constexpr bool enable_bitmask = true;
    };
}

#endif
