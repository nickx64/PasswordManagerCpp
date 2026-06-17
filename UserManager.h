//
// Created by Nicolas Liszek on 12/02/26.
//

#ifndef PASSWORDMANAGER_USERMANAGER_H
#define PASSWORDMANAGER_USERMANAGER_H
#include "User.h"
#include <vector>
#include <string>
#include <utility>
#include <optional>
#include <thread>
#include <mutex>
#include "pqxx/pqxx"

class UserManager {
private:

    pqxx::connection conn; // write connection
    pqxx::connection conn2; // read only connection
    mutable std::mutex mtx;
    User tempUser;


public:

    enum class RegisterError {
        None,
        EmptyCredentials,
        UserAlreadyExists,
        DatabaseError
    };

    enum class LoginError {
        None,
        EmptyCredentials,
        UserNotFound,
        WrongPassword,
        DatabaseError
    };

    enum class SetupRecoveryError {
        None,
        InvalidUser,
        EmptyPrompt,
        AlreadySetUp,
        DatabaseError
    };

    enum class ChangePasswordError {
        None,
        InvalidAuthentication,
        EmptyPrompt,
        InvalidUser,
        DatabaseError
    };

    enum class RecoveryQuestionError {
        None,
        InvalidUser,
        NoRecoverySet,
        DatabaseError
    };

    enum class ForgotPasswordError {
        None,
        NoRecoverySet,
        InvalidUser,
        IncorrectAnswer,
        EmptyPrompt,
        DatabaseError
    };

    UserManager() : conn("host=localhost dbname=password_manager"),
                    conn2("host=localhost dbname=password_manager"),
                    tempUser("user","pass") {
    }


    RegisterError registerUser(const User& user);

    LoginError loginUser(const std::string &username,
                         const std::string &password,
                         std::optional<User> &out_user);

    std::optional<User> findUser(const std::string &username);

    bool deleteUser(const User& victim, const User& executor);

    void listAllUsers(const User& executor,
                      std::vector<std::pair<std::string, std::string>> &out_users);

    void changeRole(const User& victim, const std::string& new_role, const User& executor);

    bool hasRecoverySet(const User& user);
    SetupRecoveryError setupRecovery(User& user,
                                     const std::string& question,
                                     const std::string& answer);
    ChangePasswordError changePassword(User& user,
                                       const std::string& current_password,
                                       const std::string& new_password);
    RecoveryQuestionError getRecoveryQuestion(const std::string& username,
                                              std::string& out_question);
    ForgotPasswordError forgotPassword(const std::string& username,
                                       const std::string& answer,
                                       const std::string& new_password);

};


#endif //PASSWORDMANAGER_USERMANAGER_H