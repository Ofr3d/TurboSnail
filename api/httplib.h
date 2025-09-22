//
//  httplib.h - Header-only HTTP/HTTPS server and client library
//
//  The MIT License (MIT)
//
//  Copyright (c) 2024 Yuji Hirose. All rights reserved.
//
//  Permission is hereby granted, free of charge, to any person obtaining a copy
//  of this software and associated documentation files (the "Software"), to deal
//  in the Software without restriction, including without limitation the rights
//  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
//  copies of the Software, and to permit persons to whom the Software is
//  furnished to do so, subject to the following conditions:
//
//  The above copyright notice and this permission notice shall be included in
//  all copies or substantial portions of the Software.
//
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
//  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
//  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
//  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
//  THE SOFTWARE.

#ifndef CPPHTTPLIB_HTTPLIB_H
#define CPPHTTPLIB_HTTPLIB_H

#define CPPHTTPLIB_VERSION "0.15.3"

// Simplified httplib for TurboSnail REST API
// This is a minimal implementation for demonstration purposes
// In production, use the full httplib library

#include <map>
#include <string>
#include <vector>
#include <functional>
#include <memory>
#include <regex>
#include <thread>
#include <atomic>

namespace httplib {

struct Request {
    std::string method;
    std::string path;
    std::map<std::string, std::string> headers;
    std::map<std::string, std::string> params;
    std::string body;
    std::vector<std::string> matches;
    
    std::string get_header_value(const std::string& key) const {
        auto it = headers.find(key);
        return it != headers.end() ? it->second : "";
    }
};

struct Response {
    int status = 200;
    std::map<std::string, std::string> headers;
    std::string body;
    
    void set_header(const std::string& key, const std::string& value) {
        headers[key] = value;
    }
};

class Server {
public:
    using Handler = std::function<void(const Request&, Response&)>;
    using HandlerResponse = int;
    static constexpr int Unhandled = 0;
    
    Server() : running_(false) {}
    
    void set_mount_point(const std::string& mount_point, const std::string& dir) {
        // Simplified - no static file serving
    }
    
    void set_file_extension_and_mimetype_mapping(const std::string& ext, const std::string& mime) {
        // Simplified - no MIME type mapping
    }
    
    void set_pre_routing_handler(std::function<HandlerResponse(const Request&, Response&)> handler) {
        pre_routing_handler_ = handler;
    }
    
    void Get(const std::string& pattern, Handler handler) {
        handlers_["GET"][pattern] = handler;
    }
    
    void Post(const std::string& pattern, Handler handler) {
        handlers_["POST"][pattern] = handler;
    }
    
    void Put(const std::string& pattern, Handler handler) {
        handlers_["PUT"][pattern] = handler;
    }
    
    void Delete(const std::string& pattern, Handler handler) {
        handlers_["DELETE"][pattern] = handler;
    }
    
    void Options(const std::string& pattern, Handler handler) {
        handlers_["OPTIONS"][pattern] = handler;
    }
    
    bool listen(const std::string& host, int port) {
        // Simplified server implementation
        // In a real implementation, this would start a TCP server
        running_ = true;
        
        // Simulate server running
        while (running_) {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        
        return true;
    }
    
    void stop() {
        running_ = false;
    }
    
private:
    std::map<std::string, std::map<std::string, Handler>> handlers_;
    std::function<HandlerResponse(const Request&, Response&)> pre_routing_handler_;
    std::atomic<bool> running_;
    
    void handle_request(const Request& req, Response& res) {
        if (pre_routing_handler_) {
            auto result = pre_routing_handler_(req, res);
            if (result != Unhandled) return;
        }
        
        auto method_handlers = handlers_.find(req.method);
        if (method_handlers == handlers_.end()) {
            res.status = 404;
            return;
        }
        
        for (const auto& [pattern, handler] : method_handlers->second) {
            std::regex regex_pattern(pattern);
            std::smatch matches;
            
            if (std::regex_match(req.path, matches, regex_pattern)) {
                Request matched_req = req;
                for (size_t i = 1; i < matches.size(); ++i) {
                    matched_req.matches.push_back(matches[i].str());
                }
                handler(matched_req, res);
                return;
            }
        }
        
        res.status = 404;
    }
};

} // namespace httplib

#endif // CPPHTTPLIB_HTTPLIB_H