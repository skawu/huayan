// SPDX-License-Identifier: Apache-2.0
// Huayan SDK v1.0.0 — Header-only C++20 client for Huayan microservices.
#ifndef HUAYAN_SDK_HPP
#define HUAYAN_SDK_HPP

#include <cstdlib>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <nlohmann/json.hpp>

namespace huayan { namespace sdk {

// ── Version ──
inline constexpr const char* VERSION = "1.0.0";

// ── Error types ──
struct Error : std::runtime_error {
    int httpStatus;
    Error(int s, const std::string& m) : std::runtime_error(m), httpStatus(s) {}
};

// ── Auth models ──
struct TokenResponse { std::string accessToken, refreshToken, userId, username; int expiresIn = 0; };
struct UserInfo { std::string id, username, email, displayName; std::vector<std::string> roles; };

// ── Project models ──
struct Project { int id = 0; std::string name, description, createdAt, updatedAt; };
struct ProjectVersion { int id = 0, projectId = 0, version = 0; std::string name, description, createdAt; };

// ── Data models ──
struct DataPoint { std::string timestamp; double value = 0.0; int quality = 0; };
struct HistoryResult { std::string tag, fromTs, toTs; int count = 0; std::vector<DataPoint> data; };
struct TrendResult { std::vector<std::string> tags; std::string fromTs, toTs; std::map<std::string, std::vector<DataPoint>> data; };
struct PredictResult { int prediction = 0; std::vector<double> probabilities; std::string model, timestamp; };
struct OrderInfo { std::string orderId, productCode, status, createdAt; int quantity = 0; };

// ── Internal HTTP client ──
class Http {
public:
    Http(const std::string& base, int timeout = 5000) : base_(base), timeout_(timeout) {}
    void setToken(const std::string& t) { token_ = t; }

    nlohmann::json get(const std::string& path, const std::map<std::string,std::string>& params = {}) {
        std::string q;
        for (auto& [k,v] : params) q += (q.empty()?"?":"&") + k + "=" + urlEncode(v);
        return request("GET", path + q, "");
    }
    nlohmann::json post(const std::string& path, const nlohmann::json& body = {}) {
        return request("POST", path, body.empty() ? "" : body.dump());
    }
    nlohmann::json put(const std::string& path, const nlohmann::json& body = {}) {
        return request("PUT", path, body.dump());
    }
    nlohmann::json patch(const std::string& path, const nlohmann::json& body = {}) {
        return request("PATCH", path, body.dump());
    }
    nlohmann::json del(const std::string& path) {
        return request("DELETE", path, "");
    }

private:
    std::string urlEncode(const std::string& s) {
        std::ostringstream oss;
        for (unsigned char c : s)
            (isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~') ? (oss << c) : (oss << '%' << std::uppercase << std::hex << (int)c);
        return oss.str();
    }
    std::pair<std::string,int> parse(const std::string& url) {
        auto p = url.find("://"); std::string r = p!=std::string::npos ? url.substr(p+3) : url;
        auto s = r.find('/'); std::string h = s!=std::string::npos ? r.substr(0,s) : r;
        auto c = h.find(':'); return c!=std::string::npos ? std::make_pair(h.substr(0,c), std::stoi(h.substr(c+1))) : std::make_pair(h, 80);
    }
    std::string pathPart(const std::string& url) {
        auto p = url.find("://"); std::string r = p!=std::string::npos ? url.substr(p+3) : url;
        auto s = r.find('/'); return s!=std::string::npos ? r.substr(s) : "/";
    }
    nlohmann::json request(const std::string& method, const std::string& path, const std::string& body) {
        auto [host, port] = parse(base_);
        std::string pp = pathPart(base_) + (path.empty() || path[0]=='/' ? "" : "/") + path;
        std::ostringstream req;
        req << method << " " << pp << " HTTP/1.1\r\nHost: " << host << "\r\nUser-Agent: huayan-sdk/1.0.0\r\nAccept: application/json\r\n";
        if (!token_.empty()) req << "Authorization: Bearer " << token_ << "\r\n";
        if (!body.empty()) req << "Content-Type: application/json\r\nContent-Length: " << body.size() << "\r\n";
        req << "Connection: close\r\n\r\n" << body;
        std::string rs = req.str();
        struct addrinfo h = {}, *ai;
        h.ai_family = AF_UNSPEC; h.ai_socktype = SOCK_STREAM;
        std::string ps = std::to_string(port);
        if (getaddrinfo(host.c_str(), ps.c_str(), &h, &ai)) throw Error(0, "DNS failed: "+host);
        int fd = socket(ai->ai_family, ai->ai_socktype, ai->ai_protocol);
        struct timeval tv = {timeout_/1000, (timeout_%1000)*1000};
        setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
        setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));
        if (connect(fd, ai->ai_addr, ai->ai_addrlen) < 0) { freeaddrinfo(ai); close(fd); throw Error(0, "Connect failed: "+host+":"+ps); }
        freeaddrinfo(ai);
        for (size_t sent=0; sent<rs.size();) { ssize_t n=send(fd, rs.data()+sent, rs.size()-sent, 0); if (n<=0) { close(fd); throw Error(0,"Send failed"); } sent+=n; }
        std::string resp; char buf[4096]; ssize_t n;
        while ((n=recv(fd, buf, sizeof(buf), 0)) > 0) resp.append(buf, n);
        close(fd);
        auto he = resp.find("\r\n\r\n"); if (he==std::string::npos) throw Error(0, "Invalid response");
        std::string hp = resp.substr(0, he), bp = resp.substr(he+4);
        auto le = hp.find("\r\n"); std::string sl = le!=std::string::npos ? hp.substr(0,le) : hp;
        auto cs = sl.find(' '); int code = cs!=std::string::npos ? std::stoi(sl.substr(cs+1,3)) : 0;
        if (code >= 400) throw Error(code, "HTTP "+std::to_string(code)+": "+bp);
        return bp.empty() ? nlohmann::json::object() : nlohmann::json::parse(bp);
    }
    std::string base_; int timeout_; std::string token_;
};

// ── AuthClient (port 8082) ──
class AuthClient {
public:
    AuthClient(const std::string& url = "http://localhost:8082") : http_(url) {}
    void setToken(const std::string& t) { http_.setToken(t); }
    bool health() { try { return http_.get("/health").value("status","")=="ok"; } catch(...) { return false; } }
    TokenResponse login(const std::string& u, const std::string& p) {
        auto j = http_.post("/api/v1/auth/login", {{"username",u},{"password",p}});
        TokenResponse r{j.value("access_token",""), j.value("refresh_token",""), j.contains("user")?j["user"].value("id",""):"", j.contains("user")?j["user"].value("username",""):"", j.value("expires_in",0)};
        http_.setToken(r.accessToken); return r;
    }
    TokenResponse registerUser(const std::string& u, const std::string& e, const std::string& p) {
        auto j = http_.post("/api/v1/auth/register", {{"username",u},{"email",e},{"password",p}});
        return {{}, {}, j.value("id",""), j.value("username",""), 0};
    }
    UserInfo getMe() {
        auto j = http_.get("/api/v1/users/me");
        UserInfo u{j.value("id",""),j.value("username",""),j.value("email",""),j.value("display_name","")};
        if (j.contains("roles")) for (auto& r : j["roles"]) u.roles.push_back(r);
        return u;
    }
    std::vector<UserInfo> listUsers(int limit=50, int offset=0) {
        auto j = http_.get("/api/v1/users", {{"limit",std::to_string(limit)},{"offset",std::to_string(offset)}});
        std::vector<UserInfo> us;
        if (j.contains("users")) for (auto& uj : j["users"]) {
            UserInfo u{uj.value("id",""),uj.value("username",""),uj.value("email",""),uj.value("display_name","")};
            if (uj.contains("roles")) for (auto& r : uj["roles"]) u.roles.push_back(r);
            us.push_back(u);
        }
        return us;
    }
private: Http http_;
};

// ── ProjectClient (port 8081) ──
class ProjectClient {
public:
    ProjectClient(const std::string& url = "http://localhost:8081") : http_(url) {}
    bool health() { try { return http_.get("/health").value("status","")=="ok"; } catch(...) { return false; } }
    Project create(const std::string& name, const std::string& desc = "") {
        nlohmann::json b{{"name",name}}; if (!desc.empty()) b["description"]=desc;
        auto j = http_.post("/api/projects", b);
        return {j.value("id",0),j.value("name",""),j.value("description",""),j.value("created_at",""),j.value("updated_at","")};
    }
    std::vector<Project> list() {
        auto j = http_.get("/api/projects"); std::vector<Project> ps;
        if (j.is_array()) for (auto& p : j)
            ps.push_back({p.value("id",0),p.value("name",""),p.value("description",""),p.value("created_at",""),p.value("updated_at","")});
        return ps;
    }
    std::optional<Project> get(int id) {
        try { auto j = http_.get("/api/projects/"+std::to_string(id)); return Project{j.value("id",0),j.value("name",""),j.value("description",""),j.value("created_at",""),j.value("updated_at","")}; }
        catch (const Error& e) { if (e.httpStatus==404) return {}; throw; }
    }
    bool remove(int id) { try { return http_.del("/api/projects/"+std::to_string(id)).value("deleted",false); } catch(const Error& e) { if (e.httpStatus==404) return false; throw; } }
private: Http http_;
};

// ── HistoryClient (port 8086) ──
class HistoryClient {
public:
    HistoryClient(const std::string& url = "http://localhost:8086") : http_(url) {}
    bool health() { try { return http_.get("/api/v1/health").value("status","")=="ok"; } catch(...) { return false; } }
    HistoryResult query(const std::string& tag, const std::string& from = "", const std::string& to = "", int limit = 1000) {
        std::map<std::string,std::string> p{{"tag",tag}}; if (!from.empty()) p["from"]=from; if (!to.empty()) p["to"]=to; p["limit"]=std::to_string(limit);
        auto j = http_.get("/api/v1/history", p); HistoryResult r{j.value("tag",""),j.value("from_ts",""),j.value("to_ts",""),j.value("count",0)};
        if (j.contains("data")) for (auto& d : j["data"]) r.data.push_back({d.value("ts",""),d.value("value",0.0),d.value("quality",0)});
        return r;
    }
    TrendResult trend(const std::vector<std::string>& tags, const std::string& from = "", const std::string& to = "", int limit = 1000) {
        std::string ts; for (size_t i=0; i<tags.size(); ++i) { if(i) ts+=","; ts+=tags[i]; }
        std::map<std::string,std::string> p{{"tags",ts}}; if (!from.empty()) p["from"]=from; if (!to.empty()) p["to"]=to; p["limit"]=std::to_string(limit);
        auto j = http_.get("/api/v1/trend", p); TrendResult r;
        if (j.contains("tags")) for (auto& t : j["tags"]) r.tags.push_back(t);
        r.fromTs=j.value("from_ts",""); r.toTs=j.value("to_ts","");
        if (j.contains("data")) for (auto it=j["data"].begin(); it!=j["data"].end(); ++it) {
            std::vector<DataPoint> v; for (auto& d : it.value()) v.push_back({d.value("ts",""),d.value("value",0.0),d.value("quality",0)});
            r.data[it.key()]=v;
        }
        return r;
    }
private: Http http_;
};

// ── AIClient (port 8083) ──
class AIClient {
public:
    AIClient(const std::string& url = "http://localhost:8083") : http_(url) {}
    bool health() { try { return http_.get("/api/v1/health").value("status","")=="ok"; } catch(...) { return false; } }
    PredictResult predict(const std::vector<double>& features, const std::string& model = "") {
        nlohmann::json b{{"features",features}}; if (!model.empty()) b["model_name"]=model;
        auto j = http_.post("/api/v1/predict", b);
        PredictResult r{j.value("prediction",0),j.contains("probabilities")?j["probabilities"].get<std::vector<double>>():std::vector<double>{},j.value("model",""),j.value("timestamp","")};
        return r;
    }
private: Http http_;
};

// ── MesClient (port 8085) ──
class MesClient {
public:
    MesClient(const std::string& url = "http://localhost:8085") : http_(url) {}
    bool health() { try { return http_.get("/api/v1/health").value("status","")=="ok"; } catch(...) { return false; } }
    OrderInfo createOrder(const std::string& orderId, const std::string& productCode, int qty) {
        auto j = http_.post("/api/v1/orders", {{"order_id",orderId},{"product_code",productCode},{"quantity",qty}});
        return {j.contains("order")?j["order"].value("order_id",""):"",j.contains("order")?j["order"].value("product_code",""):"",j.contains("order")?j["order"].value("status",""):"",j.contains("order")?j["order"].value("created_at",""):"",qty};
    }
    std::vector<OrderInfo> listOrders(const std::string& status = "") {
        std::map<std::string,std::string> p; if (!status.empty()) p["status"]=status;
        auto j = http_.get("/api/v1/orders", p); std::vector<OrderInfo> os;
        if (j.contains("orders")) for (auto& o : j["orders"])
            os.push_back({o.value("order_id",""),o.value("product_code",""),o.value("status",""),o.value("created_at",""),o.value("quantity",0)});
        return os;
    }
private: Http http_;
};

// ── Unified Client ──
struct Config {
    std::string userUrl = "http://localhost:8082", projectUrl = "http://localhost:8081",
                historyUrl = "http://localhost:8086", aiUrl = "http://localhost:8083",
                mesUrl = "http://localhost:8085";
    int timeoutMs = 5000;
};

class Client {
public:
    Client(const Config& c = {}) : auth_(c.userUrl), projects_(c.projectUrl), history_(c.historyUrl), ai_(c.aiUrl), mes_(c.mesUrl) {}
    AuthClient& auth() { return auth_; }
    ProjectClient& projects() { return projects_; }
    HistoryClient& history() { return history_; }
    AIClient& ai() { return ai_; }
    MesClient& mes() { return mes_; }
    TokenResponse login(const std::string& u, const std::string& p) { return auth_.login(u, p); }
    std::map<std::string,bool> health() { return {
        {"user-service", auth_.health()}, {"project-mgmt", projects_.health()},
        {"history", history_.health()}, {"ai", ai_.health()}, {"mes", mes_.health()}}; }
private:
    AuthClient auth_; ProjectClient projects_; HistoryClient history_; AIClient ai_; MesClient mes_;
};

}} // namespace huayan::sdk
#endif // HUAYAN_SDK_HPP
