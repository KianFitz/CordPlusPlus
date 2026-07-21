#ifndef CORDPP_ROLE_H
#define CORDPP_ROLE_H

#include <cordpp/Entities/Snowflake.h>
#include <cordpp/Permissions.h>
#include <string>

namespace cordpp {
    struct Role {
        Snowflake   Id;
        std::string Name;
        uint32      Color{};
        bool        Hoist{};
        Permissions RolePermissions{};
        bool        Managed{};
        bool        Mentionable{};

        friend bool operator==(const Role&, const Role&) = default;
    };
}

#endif