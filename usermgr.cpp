#include "usermgr.h"

#include <cctype>
#include <fstream>
#include <iomanip>
#include <sstream>

using namespace std;

// ---------------- User ----------------

User::User(const string& name, const string& pwdHash)
    : name_(name), pwdHash_(pwdHash) {}

// 口令摘要：两路 FNV 风格混合，输出 32 位十六进制串
// 说明：这只是实验用的简易散列，目的仅仅是不在文件里存明文口令，
//       真实系统应当使用带盐的 SHA-256 / bcrypt 等标准算法。
string User::hash(const string& pwd) {
    unsigned long long h1 = 1469598103934665603ULL;  // FNV 偏移基数
    unsigned long long h2 = 0x9E3779B97F4A7C15ULL;   // 黄金分割常数
    for (char ch : pwd) {
        unsigned char c = (unsigned char)ch;
        h1 ^= c;
        h1 *= 1099511628211ULL;              // FNV 质数
        h2 = (h2 ^ (h1 >> 7)) * 0x100000001B3ULL + c;
    }
    ostringstream oss;
    oss << hex << setfill('0')
        << setw(16) << h1
        << setw(16) << h2;
    return oss.str();
}

bool User::validName(const string& name) {
    if (name.size() < 3 || name.size() > 16) return false;
    if (isdigit((unsigned char)name[0])) return false; // 不能以数字开头
    for (char ch : name) {
        unsigned char c = (unsigned char)ch;
        if (!(isalnum(c) || c == '_')) return false;   // 只允许字母数字下划线
    }
    return true;
}

string User::serialize() const {
    return name_ + " " + pwdHash_;
}

bool User::parse(const string& line, User& user) {
    istringstream iss(line);
    string name, hash;
    if (!(iss >> name >> hash)) return false;
    if (hash.size() != 32) return false;
    user.name_ = name;
    user.pwdHash_ = hash;
    return true;
}

// ---------------- UserManager ----------------

UserManager::UserManager(const string& path)
    : file_(path), current_(-1) {}

bool UserManager::load() {
    users_.clear();
    current_ = -1;

    ifstream ifs(file_);
    if (!ifs) return true;  // 文件还不存在，按空用户表处理

    string line;
    while (getline(ifs, line)) {
        if (line.empty()) continue;
        User u;
        if (User::parse(line, u)) users_.push_back(u); // 坏行直接跳过
    }
    return true;
}

bool UserManager::save() const {
    ofstream ofs(file_);
    if (!ofs) return false;
    for (const auto& u : users_) ofs << u.serialize() << "\n";
    return (bool)ofs;
}

bool UserManager::reg(const string& name, const string& pwd, string& msg) {
    if (!User::validName(name)) {
        msg = "用户名需 3~16 位，只能用字母、数字、下划线，且不能以数字开头";
        return false;
    }
    if (pwd.size() < 4 || pwd.size() > 20) {
        msg = "密码长度需 4~20 位";
        return false;
    }
    for (char ch : pwd) {
        if (isspace((unsigned char)ch)) {
            msg = "密码中不能包含空格";
            return false;
        }
    }
    for (const auto& u : users_) {
        if (u.name() == name) {
            msg = "该用户名已被注册";
            return false;
        }
    }
    users_.emplace_back(name, User::hash(pwd));
    msg = "注册成功，请登录";
    return true;
}

bool UserManager::login(const string& name, const string& pwd, string& msg) {
    logout(); // 已有登录状态时先退出，避免一个会话挂两个用户

    for (size_t i = 0; i < users_.size(); ++i) {
        if (users_[i].name() != name) continue;
        if (users_[i].pwdHash() != User::hash(pwd)) {
            msg = "密码错误";
            return false;
        }
        current_ = (int)i;
        msg = "登录成功";
        return true;
    }
    msg = "用户不存在，请先注册";  // 真实系统一般不会区分这两类提示
    return false;
}

void UserManager::logout() { current_ = -1; }

string UserManager::currentName() const {
    if (current_ < 0) return "";
    return users_[current_].name();
}
