#ifndef CORDPP_USER_H
#define CORDPP_USER_H

#include "Snowflake.h"
#include <glaze/glaze.hpp>

namespace cordpp 
{
    struct User 
    {
        Snowflake                  Id;             
        std::string                Username;       
        std::string                Discriminator;  
                                                   
        std::optional<std::string> DisplayName;    
        std::optional<std::string> Avatar;         
        std::optional<bool>        IsBot;            

        friend bool operator==(const User&, const User&) = default;
    };
}



#endif