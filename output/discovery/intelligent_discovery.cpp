#include "discovery/intelligent_discovery.hpp"
#include <boost/asio.hpp>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <random>
#include <sstream>
#include <iomanip>
#include <thread>
#include <chrono>

namespace turbo_snail::discovery {

// ServiceDiscovery implementation
ServiceDiscovery& ServiceDiscovery::instance() {
    static ServiceDiscovery instance;
    return instance;
}

std::vector<ServiceDiscovery::ServiceInfo> ServiceDiscovery::discover_mdns_services(const std::string& service_type) {
    std::vector<ServiceInfo> services;

    try {
        // Create mDNS discovery socket
        boost::asio::io_context io_context;
        boost::asio::ip::udp::socket socket(io_context);
        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
        socket.set_option(boost::asio::ip::multicast::join_group(
            boost::asio::ip::address::from_string("224.0.0.251")));

        boost::asio::ip::udp::endpoint endpoint(boost::asio::ip::address::from_string("224.0.0.251"), 5353);

        // Send mDNS query
        std::string query = build_mdns_query(service_type);
        socket.send_to(boost::asio::buffer(query), endpoint);

        // Listen for responses
        boost::asio::ip::udp::endpoint sender_endpoint;
        std::vector<char> buffer(1024);
        auto start_time = std::chrono::steady_clock::now();

        while (std::chrono::steady_clock::now() - start_time < std::chrono::seconds(5)) {
            socket.set_option(boost::asio::socket_base::receive_timeout(
                boost::posix_time::milliseconds(100)));

            try {
                size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                if (bytes_received > 0) {
                    auto response = parse_mdns_response(std::string(buffer.data(), bytes_received));
                    services.insert(services.end(), response.begin(), response.end());
                }
            } catch (const boost::system::system_error&) {
                // Timeout or receive error, continue
            }
        }
    } catch (const std::exception&) {
        // Discovery failed, return empty list
    }

    return services;
}

bool ServiceDiscovery::listen_for_mdns_services(std::function<void(const ServiceInfo&)> callback) {
    if (!callback) {
        return false;
    }

    try {
        // Start mDNS listener thread
        std::thread listener_thread([this, callback]() {
            boost::asio::io_context io_context;
            boost::asio::ip::udp::socket socket(io_context);
            socket.open(boost::asio::ip::udp::v4());
            socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
            socket.bind(boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 5353));

            std::vector<char> buffer(1024);
            boost::asio::ip::udp::endpoint sender_endpoint;

            while (running_) {
                try {
                    size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                    if (bytes_received > 0) {
                        auto response = parse_mdns_response(std::string(buffer.data(), bytes_received));
                        for (const auto& service : response) {
                            callback(service);
                        }
                    }
                } catch (const boost::system::system_error&) {
                    // Ignore receive errors
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });

        listener_thread.detach();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<ServiceDiscovery::ServiceInfo> ServiceDiscovery::discover_upnp_devices() {
    std::vector<ServiceInfo> devices;

    try {
        // Send UPnP discovery message
        boost::asio::io_context io_context;
        boost::asio::ip::udp::socket socket(io_context);
        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));

        // Set up multicast
        boost::asio::ip::address multicast_address = boost::asio::ip::address::from_string("239.255.255.250");
        boost::asio::ip::udp::endpoint endpoint(multicast_address, 1900);

        // Send UPnP discovery message
        std::string message =
            "M-SEARCH * HTTP/1.1\r\n"
            "HOST: 239.255.255.250:1900\r\n"
            "MAN: \"ssdp:discover\"\r\n"
            "MX: 3\r\n"
            "ST: upnp:rootdevice\r\n"
            "\r\n";

        socket.send_to(boost::asio::buffer(message), endpoint);

        // Listen for responses
        boost::asio::ip::udp::endpoint sender_endpoint;
        std::vector<char> buffer(2048);
        auto start_time = std::chrono::steady_clock::now();

        while (std::chrono::steady_clock::now() - start_time < std::chrono::seconds(5)) {
            socket.set_option(boost::asio::socket_base::receive_timeout(
                boost::posix_time::milliseconds(100)));

            try {
                size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                if (bytes_received > 0) {
                    auto response = parse_upnp_response(std::string(buffer.data(), bytes_received), sender_endpoint.address().to_string());
                    if (response) {
                        devices.push_back(*response);
                    }
                }
            } catch (const boost::system::system_error&) {
                // Timeout or receive error, continue
            }
        }
    } catch (const std::exception&) {
        // Discovery failed, return empty list
    }

    return devices;
}

std::map<std::string, std::string> ServiceDiscovery::get_upnp_device_description(const std::string& location_url) {
    std::map<std::string, std::string> description;

    try {
        // Parse URL
        size_t protocol_pos = location_url.find("://");
        if (protocol_pos == std::string::npos) {
            return description;
        }

        std::string protocol = location_url.substr(0, protocol_pos);
        std::string remaining = location_url.substr(protocol_pos + 3);

        size_t path_pos = remaining.find('/');
        std::string host_port = remaining.substr(0, path_pos);
        std::string path = remaining.substr(path_pos);

        size_t port_pos = host_port.find(':');
        std::string host = host_port.substr(0, port_pos);
        int port = 80;

        if (port_pos != std::string::npos) {
            port = std::stoi(host_port.substr(port_pos + 1));
        }

        // Connect to device and fetch description
        boost::asio::io_context io_context;
        boost::asio::ip::tcp::socket socket(io_context);
        boost::asio::ip::tcp::resolver resolver(io_context);

        auto results = resolver.resolve(host, std::to_string(port));
        boost::asio::connect(socket, results.begin(), results.end());

        // Send HTTP request
        std::string request =
            "GET " + path + " HTTP/1.1\r\n"
            "Host: " + host + ":" + std::to_string(port) + "\r\n"
            "Connection: close\r\n"
            "\r\n";

        boost::asio::write(socket, boost::asio::buffer(request));

        // Read response
        boost::asio::streambuf response_buffer;
        boost::asio::read_until(socket, response_buffer, "\r\n\r\n");

        std::istream response_stream(&response_buffer);
        std::string status_line;
        std::getline(response_stream, status_line);

        if (status_line.find("200") != std::string::npos) {
            // Read headers
            std::string header_line;
            while (std::getline(response_stream, header_line) && header_line != "\r") {
                size_t colon_pos = header_line.find(':');
                if (colon_pos != std::string::npos) {
                    std::string key = header_line.substr(0, colon_pos);
                    std::string value = header_line.substr(colon_pos + 2);
                    value.erase(value.find_last_not_of("\r") + 1);
                    description[key] = value;
                }
            }

            // Read body
            std::string body;
            std::string body_line;
            while (std::getline(response_stream, body_line)) {
                body += body_line;
            }

            description["body"] = body;
        }

        socket.close();
    } catch (const std::exception&) {
        // Failed to fetch description
    }

    return description;
}

std::vector<ServiceDiscovery::ServiceInfo> ServiceDiscovery::discover_ssdp_services(const std::string& search_target) {
    std::vector<ServiceInfo> services;

    try {
        // Send SSDP discovery message
        boost::asio::io_context io_context;
        boost::asio::ip::udp::socket socket(io_context);
        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));

        boost::asio::ip::address multicast_address = boost::asio::ip::address::from_string("239.255.255.250");
        boost::asio::ip::udp::endpoint endpoint(multicast_address, 1900);

        std::string message =
            "M-SEARCH * HTTP/1.1\r\n"
            "HOST: 239.255.255.250:1900\r\n"
            "MAN: \"ssdp:discover\"\r\n"
            "MX: 3\r\n"
            "ST: " + search_target + "\r\n"
            "\r\n";

        socket.send_to(boost::asio::buffer(message), endpoint);

        // Listen for responses
        boost::asio::ip::udp::endpoint sender_endpoint;
        std::vector<char> buffer(1024);
        auto start_time = std::chrono::steady_clock::now();

        while (std::chrono::steady_clock::now() - start_time < std::chrono::seconds(5)) {
            socket.set_option(boost::asio::socket_base::receive_timeout(
                boost::posix_time::milliseconds(100)));

            try {
                size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                if (bytes_received > 0) {
                    auto response = parse_ssdp_response(std::string(buffer.data(), bytes_received), sender_endpoint.address().to_string());
                    if (response) {
                        services.push_back(*response);
                    }
                }
            } catch (const boost::system::system_error&) {
                // Timeout or receive error, continue
            }
        }
    } catch (const std::exception&) {
        // Discovery failed, return empty list
    }

    return services;
}

bool ServiceDiscovery::listen_for_ssdp_notifications(std::function<void(const ServiceInfo&)> callback) {
    if (!callback) {
        return false;
    }

    try {
        std::thread listener_thread([this, callback]() {
            boost::asio::io_context io_context;
            boost::asio::ip::udp::socket socket(io_context);
            socket.open(boost::asio::ip::udp::v4());
            socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));
            socket.bind(boost::asio::ip::udp::endpoint(boost::asio::ip::udp::v4(), 1900));

            // Join multicast group
            socket.set_option(boost::asio::ip::multicast::join_group(
                boost::asio::ip::address::from_string("239.255.255.250")));

            std::vector<char> buffer(1024);
            boost::asio::ip::udp::endpoint sender_endpoint;

            while (running_) {
                try {
                    size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                    if (bytes_received > 0) {
                        auto response = parse_ssdp_response(std::string(buffer.data(), bytes_received), sender_endpoint.address().to_string());
                        if (response) {
                            callback(*response);
                        }
                    }
                } catch (const boost::system::system_error&) {
                    // Ignore receive errors
                }

                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        });

        listener_thread.detach();
        return true;
    } catch (const std::exception&) {
        return false;
    }
}

std::vector<ServiceDiscovery::ServiceInfo> ServiceDiscovery::discover_wsd_services() {
    std::vector<ServiceInfo> services;

    try {
        // Send WS-Discovery message
        boost::asio::io_context io_context;
        boost::asio::ip::udp::socket socket(io_context);
        socket.open(boost::asio::ip::udp::v4());
        socket.set_option(boost::asio::ip::udp::socket::reuse_address(true));

        boost::asio::ip::address multicast_address = boost::asio::ip::address::from_string("239.255.255.250");
        boost::asio::ip::udp::endpoint endpoint(multicast_address, 3702);

        // Build WS-Discovery probe message
        std::string probe_message =
            "<soap:Envelope xmlns:soap=\"http://www.w3.org/2003/05/soap-envelope\" "
            "xmlns:wsa=\"http://schemas.xmlsoap.org/ws/2004/08/addressing\" "
            "xmlns:wsd=\"http://schemas.xmlsoap.org/ws/2005/04/discovery\">"
            "<soap:Header>"
            "<wsa:To>urn:schemas-xmlsoap-org:ws:2005:04:discovery</wsa:To>"
            "<wsa:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe</wsa:Action>"
            "<wsa:MessageID>uuid:" + generate_uuid() + "</wsa:MessageID>"
            "</soap:Header>"
            "<soap:Body>"
            "<wsd:Probe/>"
            "</soap:Body>"
            "</soap:Envelope>";

        socket.send_to(boost::asio::buffer(probe_message), endpoint);

        // Listen for responses
        boost::asio::ip::udp::endpoint sender_endpoint;
        std::vector<char> buffer(4096);
        auto start_time = std::chrono::steady_clock::now();

        while (std::chrono::steady_clock::now() - start_time < std::chrono::seconds(5)) {
            socket.set_option(boost::asio::socket_base::receive_timeout(
                boost::posix_time::milliseconds(100)));

            try {
                size_t bytes_received = socket.receive_from(boost::asio::buffer(buffer), sender_endpoint);

                if (bytes_received > 0) {
                    auto response = parse_wsd_response(std::string(buffer.data(), bytes_received), sender_endpoint.address().to_string());
                    if (response) {
                        services.push_back(*response);
                    }
                }
            } catch (const boost::system::system_error&) {
                // Timeout or receive error, continue
            }
        }
    } catch (const std::exception&) {
        // Discovery failed, return empty list
    }

    return services;
}

void ServiceDiscovery::set_discovery_interfaces(const std::vector<std::string>& interfaces) {
    std::lock_guard<std::mutex> lock(discovery_mutex_);
    discovery_interfaces_ = interfaces;
}

void ServiceDiscovery::enable_protocol(const std::string& protocol, bool enable) {
    std::lock_guard<std::mutex> lock(discovery_mutex_);
    enabled_protocols_[protocol] = enable;
}

std::string ServiceDiscovery::build_mdns_query(const std::string& service_type) {
    // Build DNS query for mDNS
    std::vector<uint8_t> query;

    // Transaction ID
    query.push_back(0x00);
    query.push_back(0x00);

    // Flags
    query.push_back(0x00);
    query.push_back(0x00);

    // Questions
    query.push_back(0x00);
    query.push_back(0x01);

    // Answer RRs
    query.push_back(0x00);
    query.push_back(0x00);

    // Authority RRs
    query.push_back(0x00);
    query.push_back(0x00);

    // Additional RRs
    query.push_back(0x00);
    query.push_back(0x00);

    // Question: service_type.local
    std::string query_name = service_type + ".local";
    for (const auto& label : split_string(query_name, '.')) {
        query.push_back(static_cast<uint8_t>(label.size()));
        query.insert(query.end(), label.begin(), label.end());
    }
    query.push_back(0x00); // End of name

    // Type: PTR (12)
    query.push_back(0x00);
    query.push_back(0x0C);

    // Class: IN (1)
    query.push_back(0x00);
    query.push_back(0x01);

    return std::string(query.begin(), query.end());
}

std::vector<ServiceDiscovery::ServiceInfo> ServiceDiscovery::parse_mdns_response(const std::string& response) {
    std::vector<ServiceInfo> services;

    try {
        // Parse DNS response
        if (response.size() < 12) {
            return services;
        }

        // Extract questions count
        uint16_t questions = (static_cast<uint8_t>(response[4]) << 8) | static_cast<uint8_t>(response[5]);

        // Extract answer RRs count
        uint16_t answer_rrs = (static_cast<uint8_t>(response[6]) << 8) | static_cast<uint8_t>(response[7]);

        // Skip header and questions
        size_t pos = 12;
        for (int i = 0; i < questions; i++) {
            // Skip question name
            while (pos < response.size() && response[pos] != 0) {
                pos += response[pos] + 1;
            }
            pos += 5; // Skip null terminator and type/class
        }

        // Parse answers
        for (int i = 0; i < answer_rrs; i++) {
            if (pos + 10 > response.size()) {
                break;
            }

            // Skip name (pointer or label)
            if ((response[pos] & 0xC0) == 0xC0) {
                pos += 2; // Pointer
            } else {
                while (pos < response.size() && response[pos] != 0) {
                    pos += response[pos] + 1;
                }
                pos += 1; // Null terminator
            }

            if (pos + 10 > response.size()) {
                break;
            }

            // Type
            uint16_t type = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
            pos += 2;

            // Class
            uint16_t cls = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
            pos += 2;

            // TTL
            uint32_t ttl = (static_cast<uint8_t>(response[pos]) << 24) |
                          (static_cast<uint8_t>(response[pos + 1]) << 16) |
                          (static_cast<uint8_t>(response[pos + 2]) << 8) |
                          static_cast<uint8_t>(response[pos + 3]);
            pos += 4;

            // Data length
            uint16_t data_length = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
            pos += 2;

            if (pos + data_length > response.size()) {
                break;
            }

            // Parse based on type
            if (type == 12) { // PTR
                ServiceInfo service;
                service.service_type = "mdns";
                service.last_seen = std::chrono::system_clock::now();
                service.ttl = ttl;

                // Extract service name
                size_t name_end = pos;
                while (name_end < pos + data_length && response[name_end] != 0) {
                    name_end += response[name_end] + 1;
                }

                if (name_end < pos + data_length) {
                    std::string service_name;
                    size_t name_pos = pos;
                    while (name_pos < name_end) {
                        uint8_t label_length = response[name_pos];
                        name_pos++;
                        if (label_length > 0) {
                            if (!service_name.empty()) {
                                service_name += ".";
                            }
                            service_name += std::string(response.data() + name_pos, response.data() + name_pos + label_length);
                            name_pos += label_length;
                        }
                    }

                    // Extract instance name and service type
                    size_t first_dot = service_name.find('.');
                    if (first_dot != std::string::npos) {
                        service.service_name = service_name.substr(0, first_dot);
                        service.hostname = service_name.substr(first_dot + 1);

                        // Try to extract IP from additional records
                        service.ip_address = extract_ip_from_mdns_additional(response, pos + data_length);

                        services.push_back(service);
                    }
                }
            }

            pos += data_length;
        }
    } catch (const std::exception&) {
        // Parse failed, return empty list
    }

    return services;
}

std::optional<ServiceDiscovery::ServiceInfo> ServiceDiscovery::parse_upnp_response(
    const std::string& response, const std::string& sender_ip) {

    try {
        std::istringstream response_stream(response);
        std::string line;
        std::map<std::string, std::string> headers;

        // Parse headers
        while (std::getline(response_stream, line) && line != "\r") {
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string key = line.substr(0, colon_pos);
                std::string value = line.substr(colon_pos + 2);
                value.erase(value.find_last_not_of("\r") + 1);
                headers[key] = value;
            }
        }

        // Check if this is a UPnP response
        if (headers.find("ST") != headers.end() || headers.find("NT") != headers.end()) {
            ServiceInfo service;
            service.service_type = "upnp";
            service.ip_address = sender_ip;
            service.hostname = headers["SERVER"];
            service.last_seen = std::chrono::system_clock::now();

            // Extract service information
            if (headers.find("ST") != headers.end()) {
                service.service_name = headers["ST"];
            } else if (headers.find("NT") != headers.end()) {
                service.service_name = headers["NT"];
            }

            // Extract location URL
            if (headers.find("LOCATION") != headers.end()) {
                service.properties["location"] = headers["LOCATION"];
            }

            // Extract USN (Unique Service Name)
            if (headers.find("USN") != headers.end()) {
                service.properties["usn"] = headers["USN"];
            }

            return service;
        }
    } catch (const std::exception&) {
        // Parse failed
    }

    return std::nullopt;
}

std::optional<ServiceDiscovery::ServiceInfo> ServiceDiscovery::parse_ssdp_response(
    const std::string& response, const std::string& sender_ip) {

    try {
        std::istringstream response_stream(response);
        std::string line;
        std::map<std::string, std::string> headers;

        // Parse headers
        while (std::getline(response_stream, line) && line != "\r") {
            size_t colon_pos = line.find(':');
            if (colon_pos != std::string::npos) {
                std::string key = line.substr(0, colon_pos);
                std::string value = line.substr(colon_pos + 2);
                value.erase(value.find_last_not_of("\r") + 1);
                headers[key] = value;
            }
        }

        // Check if this is an SSDP response
        if (headers.find("ST") != headers.end() || headers.find("NT") != headers.end()) {
            ServiceInfo service;
            service.service_type = "ssdp";
            service.ip_address = sender_ip;
            service.last_seen = std::chrono::system_clock::now();

            // Extract service information
            if (headers.find("ST") != headers.end()) {
                service.service_name = headers["ST"];
            } else if (headers.find("NT") != headers.end()) {
                service.service_name = headers["NT"];
            }

            // Extract location URL
            if (headers.find("LOCATION") != headers.end()) {
                service.properties["location"] = headers["LOCATION"];
            }

            // Extract USN
            if (headers.find("USN") != headers.end()) {
                service.properties["usn"] = headers["USN"];
            }

            return service;
        }
    } catch (const std::exception&) {
        // Parse failed
    }

    return std::nullopt;
}

std::optional<ServiceDiscovery::ServiceInfo> ServiceDiscovery::parse_wsd_response(
    const std::string& response, const std::string& sender_ip) {

    try {
        // Simple XML parsing for WS-Discovery responses
        if (response.find("ProbeMatches") != std::string::npos) {
            ServiceInfo service;
            service.service_type = "wsd";
            service.ip_address = sender_ip;
            service.last_seen = std::chrono::system_clock::now();
            service.service_name = "wsd-device";

            // Extract endpoint reference
            size_t epr_start = response.find("<wsa:EndpointReference>");
            if (epr_start != std::string::npos) {
                size_t epr_end = response.find("</wsa:EndpointReference>", epr_start);
                if (epr_end != std::string::npos) {
                    std::string epr = response.substr(epr_start + 22, epr_end - epr_start - 22);
                    service.properties["endpoint"] = epr;
                }
            }

            return service;
        }
    } catch (const std::exception&) {
        // Parse failed
    }

    return std::nullopt;
}

std::string ServiceDiscovery::extract_ip_from_mdns_additional(const std::string& response, size_t start_pos) {
    size_t pos = start_pos;

    while (pos + 10 < response.size()) {
        // Skip name
        if ((response[pos] & 0xC0) == 0xC0) {
            pos += 2; // Pointer
        } else {
            while (pos < response.size() && response[pos] != 0) {
                pos += response[pos] + 1;
            }
            pos += 1; // Null terminator
        }

        if (pos + 10 > response.size()) {
            break;
        }

        // Type
        uint16_t type = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
        pos += 2;

        // Class
        uint16_t cls = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
        pos += 2;

        // TTL
        pos += 4;

        // Data length
        uint16_t data_length = (static_cast<uint8_t>(response[pos]) << 8) | static_cast<uint8_t>(response[pos + 1]);
        pos += 2;

        if (pos + data_length > response.size()) {
            break;
        }

        // Parse A record (IPv4)
        if (type == 1 && data_length == 4) {
            std::string ip = std::to_string(static_cast<uint8_t>(response[pos])) + "." +
                           std::to_string(static_cast<uint8_t>(response[pos + 1])) + "." +
                           std::to_string(static_cast<uint8_t>(response[pos + 2])) + "." +
                           std::to_string(static_cast<uint8_t>(response[pos + 3]));
            return ip;
        }

        // Parse AAAA record (IPv6)
        if (type == 28 && data_length == 16) {
            // Simple IPv6 formatting
            std::string ip;
            for (int i = 0; i < 16; i += 2) {
                if (i > 0) {
                    ip += ":";
                }
                char hex[8];
                snprintf(hex, sizeof(hex), "%02x%02x",
                        static_cast<uint8_t>(response[pos + i]),
                        static_cast<uint8_t>(response[pos + i + 1]));
                ip += hex;
            }
            return ip;
        }

        pos += data_length;
    }

    return "";
}

std::vector<std::string> ServiceDiscovery::split_string(const std::string& str, char delimiter) {
    std::vector<std::string> result;
    std::stringstream ss(str);
    std::string token;

    while (std::getline(ss, token, delimiter)) {
        result.push_back(token);
    }

    return result;
}

std::string ServiceDiscovery::generate_uuid() {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<> dist(0, 15);

    std::stringstream ss;
    ss << std::hex;

    for (int i = 0; i < 16; i++) {
        if (i == 4 || i == 6 || i == 8 || i == 10) {
            ss << "-";
        }
        ss << dist(gen);
    }

    return ss.str();
}

void ServiceDiscovery::mdns_listener_worker() {
    // mDNS listener implementation
}

void ServiceDiscovery::ssdp_listener_worker() {
    // SSDP listener implementation
}

// Additional discovery implementation classes would follow similar patterns
// NetworkAnalyzer, DeviceFingerprinter, IntelligentDiscovery, etc.

} // namespace turbo_snail::discovery