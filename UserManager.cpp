//
// Created by Nicolas Liszek on 12/02/26.
//

#include "UserManager.h"
#include "User.h"
#include <iostream>
#include <set>
#include "pqxx/pqxx"

UserManager::RegisterError UserManager::registerUser(const User& user) {

    using ErrorType = RegisterError;
    ErrorType error = ErrorType::None;

    try {
        pqxx::work txn(conn);

        if (user.get_username().empty() || user.password.empty()) {
            error = ErrorType::EmptyCredentials;
        } else {
            pqxx::result r = txn.exec(
                "select id from users where username = " + txn.quote(user.get_username())
            );

            if (!r.empty()) {
                error = ErrorType::UserAlreadyExists;
            } else {
                txn.exec(
                    "insert into users (username, password) values ("
                    + txn.quote(user.get_username()) + ","
                    + txn.quote(user.password) + ")"
                );
                txn.commit();
            }
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }

    switch (error) {
        case ErrorType::EmptyCredentials:
            std::cerr << "Username or password is empty!" << std::endl;
            break;

        case ErrorType::UserAlreadyExists:
            std::cerr << "User already exists!" << std::endl;
            break;

        case ErrorType::DatabaseError:
            //
            break;

        case ErrorType::None:
            break;
    }

    return error;
}

UserManager::LoginError UserManager::loginUser(const std::string &username,
                                               const std::string &password,
                                               std::optional<User> &out_user) {

    using ErrorType = LoginError;
    ErrorType error = ErrorType::None;

    try {
        if (username.empty() || password.empty()) {
            error = ErrorType::EmptyCredentials;
        } else {
            pqxx::nontransaction txn(conn2);

            pqxx::result r = txn.exec(
                "select username, password from users where username = " + txn.quote(username)
            );

            if (r.empty()) {
                error = ErrorType::UserNotFound;
            } else if (r[0]["password"].as<std::string>() != password) {
                error = ErrorType::WrongPassword;
            } else {
                out_user = User(
                    r[0]["username"].as<std::string>(),
                    r[0]["password"].as<std::string>()
                );
            }
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }

    switch (error) {
        case ErrorType::EmptyCredentials:
            std::cerr << "Username or password is empty!" << std::endl;
            break;

        case ErrorType::UserNotFound:
            std::cerr << "User not found!" << std::endl;
            break;

        case ErrorType::WrongPassword:
            std::cerr << "Incorrect password!" << std::endl;
            break;

        case ErrorType::DatabaseError:
            // already logged in the catch block
            break;

        case ErrorType::None:
            break;
    }

    return error;
}

std::optional<User> UserManager::findUser(const std::string &username) {  // metoda bez locka

    try {
        pqxx::nontransaction txn(conn2);

        pqxx::result result = txn.exec(
            "select username, password from users where username = " + txn.quote(username)
        );

        if (result.empty()) {
            return std::nullopt;
        }

        User user(result[0]["username"].as<std::string>(), result[0]["password"].as<std::string>());

        return user;

    }
    catch (const std::exception& e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return std::nullopt;
    }
}


bool UserManager::deleteUser(const User& victim, const User& executor) {
    const std::set<std::string> perms = {"ADMIN", "ROOT"};

    enum class ErrorType {
        None,
        InsufficientPerms,
        VictimIsRoot,
        SelfDeletion,
        NotFound,
        InvalidExecutor
    };

    ErrorType error = ErrorType::None;

    bool deleted = false;

    try {
        pqxx::work txn(conn);

        pqxx::result executorResult = txn.exec(
            "select role::text from users where username = " + txn.quote(executor.get_username())
        );

        std::string executorRole;

            if (executorResult.empty()) {
                error = ErrorType::InvalidExecutor;
            } else {
                executorRole = executorResult[0]["role"].as<std::string>();

                if (!perms.contains(executorRole)) {
                    error = ErrorType::InsufficientPerms;

                } else if (executor.get_username() == victim.get_username()) {
                    error = ErrorType::SelfDeletion;

                } else {
                    // łapiemy role celu (victima)
                    pqxx::result victimResult = txn.exec(
                        "select role::text from users where username = " + txn.quote(victim.get_username())
                    );

                    if (victimResult.empty()) {
                        error = ErrorType::NotFound;
                    } else if (victimResult[0]["role"].as<std::string>() == "ROOT") {
                        error = ErrorType::VictimIsRoot;
                    } else {
                        txn.exec(
                            "delete from users where username = " + txn.quote(victim.get_username())
                            );
                        deleted = true;
                    }
                }
            }

            txn.commit();

        // łapiemy error z bazy danych jeśli taki sie pojawi
    } catch (const std::exception& e) {
        std::cerr << "DB error: " << e.what() << std::endl;
        return false;
    }
        // reszta errorów, jeśli jakiś wyłapaliśmy
    switch (error) {
        case ErrorType::InsufficientPerms:
            std::cerr << "Insufficient permission!" << std::endl;
            break;

        case ErrorType::VictimIsRoot:
            std::cerr << "ROOT is immortal!" << std::endl;
            break;

        case ErrorType::SelfDeletion:
            std::cerr << "Cannot delete your own account!" << std::endl;
            break;

        case ErrorType::NotFound:
            std::cerr << "Account not found!" << std::endl;
            break;

        case ErrorType::InvalidExecutor:
            std::cerr << "Invalid executor!" << std::endl;
            break;

        case ErrorType::None:
            break;

    }

    return deleted;
}


void UserManager::listAllUsers(const User& executor,
                               std::vector<std::pair<std::string, std::string>> &out_users) {
    out_users.clear();

    try {
        pqxx::nontransaction txn(conn2);

        pqxx::result executorResult = txn.exec(
        "select role::text from users where username = " + txn.quote(executor.get_username())
        );

        if (executorResult.empty()) {
            std::cerr << "Executor not found!" << std::endl;
            return;
        }

        std::string query;


        if (auto executorRole = executorResult[0]["role"].as<std::string>(); executorRole == "USER") {
            query = "select username, role::text from users where role in ('USER', 'MOD')";
        } else if (executorRole == "MOD" || executorRole == "ADMIN") {
            query = "select username, role::text from users where role in ('USER', 'MOD', 'ADMIN')";
        } else {
            query = "select username, role::text from users";
            }

        for (pqxx::result r = txn.exec(query); const auto& row : r) {
            out_users.emplace_back(
                row["username"].as<std::string>(),
                row["role"].as<std::string>()
            );
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
    }
}

void UserManager::changeRole(const User& victim, const std::string& new_role, const User& executor) {
    const std::set<std::string> roles = {"USER", "MOD", "ADMIN"};
    const std::set<std::string> perms = {"ADMIN", "ROOT"};
    
    enum class ErrorType {
        None,
        InsufficientPerms,
        SelfRoleChange,
        NotFound,
        InvalidExecutor,
        InvalidRole
    };

    ErrorType error = ErrorType::None;

    try {
        pqxx::work txn(conn);

        pqxx::result executorResult = txn.exec(
        "select role::text from users where username = " + txn.quote(executor.get_username())
        );

        if (executorResult.empty()) {
            error = ErrorType::InvalidExecutor;
        } else {
            if (std ::string executorRole = executorResult[0]["role"].as<std::string>(); !perms.contains(executorRole)) {
                error = ErrorType::InsufficientPerms;
            } else if (executor.get_username() == victim.get_username()) {
                error = ErrorType::SelfRoleChange;
            } else if (!roles.contains(new_role)) {
                error = ErrorType::InvalidRole;
            } else {
                pqxx::result victimResult = txn.exec(
                        "select role::text from users where username = " + txn.quote(victim.get_username())
                        );

                if (victimResult.empty()) {
                    error = ErrorType::NotFound;
                } else {
                    if (auto victimRole = victimResult[0]["role"].as<std::string>(); victimRole == "ROOT" || victimRole == "ADMIN") {
                        error = ErrorType::InsufficientPerms;
                    } else {
                        txn.exec(
                            "update users set role = " + txn.quote(new_role) + " where username = " + txn.quote(victim.get_username())
                        );
                    }
                }

            }
        }

        txn.commit();


    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
    }
    
    switch (error) {
        case ErrorType::InsufficientPerms:
            std::cerr << "Insufficient permission!" << std::endl;
            break;

        case ErrorType::SelfRoleChange:
            std::cerr << "Cannot change your own role!" << std::endl;
            break;

        case ErrorType::NotFound:
            std::cerr << "Account not found!" << std::endl;
            break;

        case ErrorType::InvalidExecutor:
            std::cerr << "Invalid executor!" << std::endl;
            break;

        case ErrorType::InvalidRole:
            std::cerr << "Set role does not exist!" << std::endl;
            break;

        case ErrorType::None:
            break;

    }
}

// potrzebny update kiedy dodany zostanie interfejs UI
// zamiast brać linie z konsoli, trzeba obsłużyć to popup'em
bool UserManager::hasRecoverySet(const User& user) {
    try {
        pqxx::nontransaction txn(conn2);

        pqxx::result r = txn.exec(
            "select has_recovery_set from users where username = " + txn.quote(user.get_username())
        );

        if (r.empty()) {
            return false;
        }

        return r[0][0].as<bool>();
    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return false;
    }
}

UserManager::SetupRecoveryError UserManager::setupRecovery(User& user,
                                                           const std::string& question,
                                                           const std::string& answer) {

    using ErrorType = SetupRecoveryError;
    ErrorType error = ErrorType::None;

    try {
        pqxx::work txn(conn);

        pqxx::result r = txn.exec(
            "select has_recovery_set from users where username = " + txn.quote(user.get_username())
        );

        if (r.empty()) {
            error = ErrorType::InvalidUser;
        }
        else if (r[0][0].as<bool>()) {
            error = ErrorType::AlreadySetUp;
        }
        else if (answer.empty() || question.empty()) {
            error = ErrorType::EmptyPrompt;
        }
        else {
            user.recovery_question = question;
            user.recovery_answer = answer;

            txn.exec(
                "update users set recovery_question = " + txn.quote(user.recovery_question) +
                ", recovery_answer = " + txn.quote(user.recovery_answer) +
                ", has_recovery_set = TRUE where username = " + txn.quote(user.get_username())
            );

            txn.commit();
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }

    switch (error) {
        case ErrorType::AlreadySetUp:
            std::cerr << "This user has the recovery sequence already set up!" << std::endl;
            break;

        case ErrorType::EmptyPrompt:
            std::cerr << "Answer/Question is empty!" << std::endl;
            break;

        case ErrorType::InvalidUser:
            std::cerr << "User not found!" << std::endl;
            break;

        case ErrorType::DatabaseError:
            break;

        case ErrorType::None:
            break;
    }

    return error;
}

// potrzebny update kiedy dodany zostanie interfejs UI
// zamiast brać linie z konsoli, trzeba obsłużyć to popup'em
UserManager::ChangePasswordError UserManager::changePassword(User& user,
                                                           const std::string& current_password,
                                                           const std::string& new_password) {

    using ErrorType = ChangePasswordError;
    ErrorType error = ErrorType::None;

    try {
        pqxx::work txn(conn);

        pqxx::result r = txn.exec(
        "select password from users where username = " + txn.quote(user.get_username())
        );

        if (r.empty()) {
            error = ErrorType::InvalidUser;
        }
        else if (current_password.empty() || new_password.empty()) {
            error = ErrorType::EmptyPrompt;
        }
        else if (r[0][0].as<std::string>() != current_password) {
            error = ErrorType::InvalidAuthentication;
        }
        else {
            txn.exec(
                "update users set password = " + txn.quote(new_password) +
                " where username = " + txn.quote(user.get_username())
            );

            txn.commit();
            user.password = new_password;
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }

    switch (error) {
        case ErrorType::InvalidAuthentication:
            std::cerr << "Incorrect current password!" << std::endl;
            break;

        case ErrorType::EmptyPrompt:
            std::cerr << "Password input is empty!" << std::endl;
            break;

        case ErrorType::InvalidUser:
            std::cerr << "User not found!" << std::endl;
            break;

        case ErrorType::DatabaseError:
            break;

        case ErrorType::None:
            break;
    }

    return error;
}

// potrzebny update kiedy dodany zostanie interfejs UI
// zamiast brać linie z konsoli, trzeba obsłużyć to popup'em
UserManager::RecoveryQuestionError UserManager::getRecoveryQuestion(const std::string& username,
                                                                    std::string& out_question) {
    using ErrorType = RecoveryQuestionError;

    try {
        pqxx::nontransaction txn(conn2);

        pqxx::result r = txn.exec(
            "select has_recovery_set, recovery_question from users where username = "
            + txn.quote(username)
        );

        if (r.empty()) {
            return ErrorType::InvalidUser;
        }

        if (!r[0][0].as<bool>()) {
            return ErrorType::NoRecoverySet;
        }

        out_question = r[0][1].as<std::string>();
        return ErrorType::None;

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }
}

UserManager::ForgotPasswordError UserManager::forgotPassword(const std::string& username,
                                                             const std::string& answer,
                                                             const std::string& new_password) {

    using ErrorType = ForgotPasswordError;
    ErrorType error = ErrorType::None;

    try {
        pqxx::work txn(conn);

        pqxx::result r = txn.exec(
            "select has_recovery_set, recovery_answer from users where username = "
            + txn.quote(username)
        );

        if (r.empty()) {
            error = ErrorType::InvalidUser;
        }
        else if (!r[0][0].as<bool>()) {
            error = ErrorType::NoRecoverySet;
        }
        else if (answer.empty() || new_password.empty()) {
            error = ErrorType::EmptyPrompt;
        }
        else if (r[0][1].as<std::string>() != answer) {
            error = ErrorType::IncorrectAnswer;
        }
        else {
            txn.exec(
                "update users set password = " + txn.quote(new_password) +
                " where username = " + txn.quote(username)
            );

            txn.commit();
        }

    } catch (const std::exception &e) {
        std::cerr << "DB error:" << e.what() << std::endl;
        return ErrorType::DatabaseError;
    }

    switch (error) {
        case ErrorType::NoRecoverySet:
            std::cerr << "This user has not set up a recovery sequence!" << std::endl;
            break;

        case ErrorType::InvalidUser:
            std::cerr << "User not found!" << std::endl;
            break;

        case ErrorType::IncorrectAnswer:
            std::cerr << "Incorrect answer to the recovery question!" << std::endl;
            break;

        case ErrorType::EmptyPrompt:
            std::cerr << "Input is empty!" << std::endl;
            break;

        case ErrorType::DatabaseError:
            break;

        case ErrorType::None:
            break;
    }

    return error;
}

