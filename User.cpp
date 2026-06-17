//
// Created by Nicolas Liszek on 12/02/26.
//

#include "User.h"
#include <iostream>
#include <string>
#include "pqxx/pqxx"

User::User(std::string user, std::string pass)
    : user_name(user), password(pass) {}


