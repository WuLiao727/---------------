// 用户管理模块：负责用户注册、登录、登出，以及 users.dat 的读写
#ifndef USERMGR_H
#define USERMGR_H

#include <string>
#include <vector>

// 一个注册用户：用户名 + 口令摘要
class User {
    std::string name_;     // 用户名
    std::string pwdHash_;  // 口令摘要（不存明文）
public:
    User() = default;
    User(const std::string& name, const std::string& pwdHash);

    const std::string& name() const { return name_; }
    const std::string& pwdHash() const { return pwdHash_; }

    // 把明文口令转成摘要串；注册与登录调用同一个函数，保证可比对
    static std::string hash(const std::string& pwd);

    // 用户名规则：3~16 位，只允许字母、数字、下划线，且不能以数字开头
    static bool validName(const std::string& name);

    // 存盘用：一行 "用户名 摘要"
    std::string serialize() const;
    // 读盘用：按空格切开一行，失败返回 false
    static bool parse(const std::string& line, User& user);
};

// 用户管理器：维护用户表、当前登录状态
class UserManager {
    std::vector<User> users_;  // 全部注册用户
    std::string       file_;   // 用户数据文件
    int               current_;// 当前登录用户下标，-1 表示未登录

public:
    explicit UserManager(const std::string& path = "users.dat");

    // 读取用户表；文件不存在时按空表处理（首次运行）
    bool load();
    // 保存用户表
    bool save() const;

    // 注册：用户名重复、用户名非法、口令为空或过短都会失败，原因写进 msg
    bool reg(const std::string& name, const std::string& pwd, std::string& msg);
    // 登录：成功则记录当前用户
    bool login(const std::string& name, const std::string& pwd, std::string& msg);
    // 登出：把当前用户清空
    void logout();

    bool isLogin() const { return current_ >= 0; }
    // 当前登录用户名；未登录时返回空串
    std::string currentName() const;
    int userCount() const { return (int)users_.size(); }
};

#endif // USERMGR_H
