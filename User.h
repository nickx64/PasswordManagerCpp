//
// Created by Nicolas Liszek on 12/02/26.
//

#ifndef PASSWORDMANAGER_USER_H
#define PASSWORDMANAGER_USER_H
#include <set>
#include <string>

class UserManager;

class RolePasskey {

private:
    RolePasskey() = default;
};

class User {

private:
    std::string user_name;
    std::string password;
    std::string recovery_question;
    std::string recovery_answer;
    bool has_recovery_set = false;

public:
    
    User(std::string user, std::string pass);

    void setup_recovery();

    void change_password();

    void forgot_password();

    std::string get_username() const {return user_name; }

    friend class UserManager;

};



#endif //PASSWORDMANAGER_USER_H