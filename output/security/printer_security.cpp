#include "security/printer_security.hpp"
#include <boost/asio.hpp>
#include <boost/asio/ssl.hpp>
#include <boost/beast.hpp>
#include <boost/beast/ssl.hpp>
#include <openssl/evp.h>
#include <openssl/pem.h>
#include <openssl/x509.h>
#include <openssl/rand.h>
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <algorithm>

namespace turbo_snail::security {

// Security implementation
Security& Security::instance() {
    static Security instance;
    return instance;
}

void Security::initialize(const SecurityConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Initialize OpenSSL
    SSL_library_init();
    OpenSSL_add_all_algorithms();
    SSL_load_error_strings();

    // Initialize random number generator
    if (RAND_poll() != 1) {
        throw std::runtime_error("Failed to initialize random number generator");
    }

    // Initialize certificate store
    CertificateStore::instance().initialize(config.certificate_store_path);

    // Initialize session manager
    SessionManager::instance().initialize(config.session_timeout);

    initialized_ = true;
}

void Security::shutdown() {
    std::lock_guard<std::mutex> lock(config_mutex_);

    SessionManager::instance().cleanup_expired_sessions();
    initialized_ = false;
}

bool Security::validate_request(const std::string& request_data, const ValidationContext& context) {
    if (!initialized_) {
        throw std::runtime_error("Security system not initialized");
    }

    // Basic input validation
    if (request_data.empty()) {
        return false;
    }

    // Size validation
    if (request_data.size() > config_.max_request_size) {
        return false;
    }

    // Check for suspicious patterns
    static const std::vector<std::string> suspicious_patterns = {
        "<script", "javascript:", "data:", "vbscript:",
        "onload=", "onerror=", "eval(", "exec("
    };

    for (const auto& pattern : suspicious_patterns) {
        if (request_data.find(pattern) != std::string::npos) {
            return false;
        }
    }

    return true;
}

std::string Security::generate_token(size_t length) {
    std::vector<unsigned char> buffer(length);

    if (RAND_bytes(buffer.data(), length) != 1) {
        throw std::runtime_error("Failed to generate random token");
    }

    std::stringstream ss;
    for (unsigned char byte : buffer) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }

    return ss.str();
}

std::string Security::hash_password(const std::string& password, const std::string& salt) {
    EVP_MD_CTX* ctx = EVP_MD_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create hash context");
    }

    std::string salted_password = password + salt;

    if (EVP_DigestInit_ex(ctx, EVP_sha256(), nullptr) != 1) {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize hash");
    }

    if (EVP_DigestUpdate(ctx, salted_password.data(), salted_password.size()) != 1) {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to update hash");
    }

    std::vector<unsigned char> hash(EVP_MD_size(EVP_sha256()));
    unsigned int hash_len;

    if (EVP_DigestFinal_ex(ctx, hash.data(), &hash_len) != 1) {
        EVP_MD_CTX_free(ctx);
        throw std::runtime_error("Failed to finalize hash");
    }

    EVP_MD_CTX_free(ctx);

    std::stringstream ss;
    for (unsigned char byte : hash) {
        ss << std::hex << std::setw(2) << std::setfill('0') << static_cast<int>(byte);
    }

    return ss.str();
}

bool Security::verify_password(const std::string& password, const std::string& salt, const std::string& hash) {
    std::string computed_hash = hash_password(password, salt);
    return computed_hash == hash;
}

std::string Security::encrypt_data(const std::string& data, const std::string& key) {
    // Simple AES encryption using OpenSSL EVP
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create cipher context");
    }

    // Generate IV
    std::vector<unsigned char> iv(EVP_CIPHER_iv_length(EVP_aes_256_cbc()));
    if (RAND_bytes(iv.data(), iv.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to generate IV");
    }

    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr,
                          reinterpret_cast<const unsigned char*>(key.data()), iv.data()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize encryption");
    }

    std::vector<unsigned char> encrypted(data.size() + EVP_MAX_BLOCK_LENGTH);
    int encrypted_len;

    if (EVP_EncryptUpdate(ctx, encrypted.data(), &encrypted_len,
                         reinterpret_cast<const unsigned char*>(data.data()), data.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to encrypt data");
    }

    int final_len;
    if (EVP_EncryptFinal_ex(ctx, encrypted.data() + encrypted_len, &final_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to finalize encryption");
    }

    encrypted_len += final_len;

    EVP_CIPHER_CTX_free(ctx);

    // Prepend IV to encrypted data
    std::string result(reinterpret_cast<char*>(iv.data()), iv.size());
    result.append(reinterpret_cast<char*>(encrypted.data()), encrypted_len);

    return result;
}

std::string Security::decrypt_data(const std::string& encrypted_data, const std::string& key) {
    if (encrypted_data.size() < EVP_CIPHER_iv_length(EVP_aes_256_cbc())) {
        throw std::runtime_error("Invalid encrypted data");
    }

    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        throw std::runtime_error("Failed to create cipher context");
    }

    // Extract IV
    const unsigned char* iv_ptr = reinterpret_cast<const unsigned char*>(encrypted_data.data());
    const unsigned char* data_ptr = iv_ptr + EVP_CIPHER_iv_length(EVP_aes_256_cbc());
    int data_len = encrypted_data.size() - EVP_CIPHER_iv_length(EVP_aes_256_cbc());

    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr,
                          reinterpret_cast<const unsigned char*>(key.data()), iv_ptr) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to initialize decryption");
    }

    std::vector<unsigned char> decrypted(data_len);
    int decrypted_len;

    if (EVP_DecryptUpdate(ctx, decrypted.data(), &decrypted_len, data_ptr, data_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to decrypt data");
    }

    int final_len;
    if (EVP_DecryptFinal_ex(ctx, decrypted.data() + decrypted_len, &final_len) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        throw std::runtime_error("Failed to finalize decryption");
    }

    decrypted_len += final_len;

    EVP_CIPHER_CTX_free(ctx);

    return std::string(reinterpret_cast<char*>(decrypted.data()), decrypted_len);
}

// SSL implementation
SSL& SSL::instance() {
    static SSL instance;
    return instance;
}

void SSL::initialize(const SSLConfig& config) {
    std::lock_guard<std::mutex> lock(config_mutex_);
    config_ = config;

    // Create SSL context
    if (config_.use_tls_1_3) {
        ssl_context_ = std::make_unique<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv13);
    } else {
        ssl_context_ = std::make_unique<boost::asio::ssl::context>(boost::asio::ssl::context::tlsv12);
    }

    // Set SSL options
    ssl_context_->set_options(
        boost::asio::ssl::context::default_workarounds |
        boost::asio::ssl::context::no_sslv2 |
        boost::asio::ssl::context::no_sslv3 |
        boost::asio::ssl::context::single_dh_use
    );

    // Load certificate and private key
    if (!config_.certificate_path.empty()) {
        ssl_context_->use_certificate_chain_file(config_.certificate_path);
        ssl_context_->use_private_key_file(config_.private_key_path, boost::asio::ssl::context::pem);
    }

    // Load CA certificates
    if (!config_.ca_path.empty()) {
        ssl_context_->load_verify_file(config_.ca_path);
    }

    // Set verification mode
    if (config_.verify_peer) {
        ssl_context_->set_verify_mode(boost::asio::ssl::verify_peer | boost::asio::ssl::verify_fail_if_no_peer_cert);
    } else {
        ssl_context_->set_verify_mode(boost::asio::ssl::verify_none);
    }

    initialized_ = true;
}

std::unique_ptr<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>> SSL::create_ssl_socket(
    boost::asio::io_context& io_context) {

    if (!initialized_) {
        throw std::runtime_error("SSL not initialized");
    }

    return std::make_unique<boost::asio::ssl::stream<boost::asio::ip::tcp::socket>>(io_context, *ssl_context_);
}

bool SSL::verify_certificate(const std::string& hostname, boost::asio::ssl::verify_context& ctx) {
    if (!config_.verify_peer) {
        return true;
    }

    X509* cert = X509_STORE_CTX_get0_cert(ctx.native_handle());
    if (!cert) {
        return false;
    }

    // Verify certificate chain
    if (X509_verify_cert(ctx.native_handle()) != 1) {
        return false;
    }

    // Verify hostname
    if (config_.verify_hostname) {
        char subject_name[256];
        X509_NAME_get_text_by_NID(X509_get_subject_name(cert), NID_commonName, subject_name, sizeof(subject_name));

        if (hostname != subject_name) {
            // Check subject alternative names
            STACK_OF(GENERAL_NAME)* sans = (STACK_OF(GENERAL_NAME)*)X509_get_ext_d2i(cert, NID_subject_alt_name, NULL, NULL);
            if (sans) {
                bool found = false;
                for (int i = 0; i < sk_GENERAL_NAME_num(sans); i++) {
                    GENERAL_NAME* san = sk_GENERAL_NAME_value(sans, i);
                    if (san->type == GEN_DNS) {
                        const char* san_name = (const char*)ASN1_STRING_get0_data(san->d.dNSName);
                        if (hostname == san_name) {
                            found = true;
                            break;
                        }
                    }
                }
                sk_GENERAL_NAME_free(sans);
                if (!found) {
                    return false;
                }
            } else {
                return false;
            }
        }
    }

    return true;
}

// CertificateStore implementation
CertificateStore& CertificateStore::instance() {
    static CertificateStore instance;
    return instance;
}

void CertificateStore::initialize(const std::string& store_path) {
    std::lock_guard<std::mutex> lock(store_mutex_);
    store_path_ = store_path;

    // Create store directory if it doesn't exist
    if (!store_path_.empty()) {
        std::filesystem::create_directories(store_path_);
    }

    // Load existing certificates
    load_certificates();
}

bool CertificateStore::add_certificate(const std::string& cert_data, const std::string& name) {
    std::lock_guard<std::mutex> lock(store_mutex_);

    try {
        BIO* bio = BIO_new_mem_buf(cert_data.data(), cert_data.size());
        if (!bio) {
            return false;
        }

        X509* cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
        BIO_free(bio);

        if (!cert) {
            return false;
        }

        // Extract certificate fingerprint
        unsigned char fingerprint[EVP_MAX_MD_SIZE];
        unsigned int fingerprint_len;

        if (X509_digest(cert, EVP_sha256(), fingerprint, &fingerprint_len) != 1) {
            X509_free(cert);
            return false;
        }

        std::string fingerprint_str;
        for (unsigned int i = 0; i < fingerprint_len; i++) {
            char hex[3];
            snprintf(hex, sizeof(hex), "%02x", fingerprint[i]);
            fingerprint_str += hex;
        }

        // Store certificate
        certificates_[fingerprint_str] = {name, cert_data, std::chrono::system_clock::now()};

        X509_free(cert);

        // Save to file
        if (!store_path_.empty()) {
            std::filesystem::path cert_path = std::filesystem::path(store_path_) / (fingerprint_str + ".pem");
            std::ofstream file(cert_path);
            file << cert_data;
        }

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool CertificateStore::remove_certificate(const std::string& fingerprint) {
    std::lock_guard<std::mutex> lock(store_mutex_);

    auto it = certificates_.find(fingerprint);
    if (it == certificates_.end()) {
        return false;
    }

    certificates_.erase(it);

    // Remove file
    if (!store_path_.empty()) {
        std::filesystem::path cert_path = std::filesystem::path(store_path_) / (fingerprint + ".pem");
        std::filesystem::remove(cert_path);
    }

    return true;
}

bool CertificateStore::is_certificate_trusted(const std::string& fingerprint) const {
    std::lock_guard<std::mutex> lock(store_mutex_);
    return certificates_.find(fingerprint) != certificates_.end();
}

std::vector<std::string> CertificateStore::get_trusted_certificates() const {
    std::lock_guard<std::mutex> lock(store_mutex_);

    std::vector<std::string> result;
    for (const auto& [fingerprint, info] : certificates_) {
        result.push_back(fingerprint);
    }

    return result;
}

void CertificateStore::load_certificates() {
    if (store_path_.empty()) {
        return;
    }

    try {
        for (const auto& entry : std::filesystem::directory_iterator(store_path_)) {
            if (entry.path().extension() == ".pem") {
                std::ifstream file(entry.path());
                std::string cert_data((std::istreambuf_iterator<char>(file)),
                                    std::istreambuf_iterator<char>());

                if (!cert_data.empty()) {
                    BIO* bio = BIO_new_mem_buf(cert_data.data(), cert_data.size());
                    if (bio) {
                        X509* cert = PEM_read_bio_X509(bio, nullptr, nullptr, nullptr);
                        BIO_free(bio);

                        if (cert) {
                            unsigned char fingerprint[EVP_MAX_MD_SIZE];
                            unsigned int fingerprint_len;

                            if (X509_digest(cert, EVP_sha256(), fingerprint, &fingerprint_len) == 1) {
                                std::string fingerprint_str;
                                for (unsigned int i = 0; i < fingerprint_len; i++) {
                                    char hex[3];
                                    snprintf(hex, sizeof(hex), "%02x", fingerprint[i]);
                                    fingerprint_str += hex;
                                }

                                certificates_[fingerprint_str] = {
                                    entry.path().stem().string(),
                                    cert_data,
                                    std::chrono::system_clock::now()
                                };
                            }

                            X509_free(cert);
                        }
                    }
                }
            }
        }
    } catch (const std::exception&) {
        // Ignore errors during certificate loading
    }
}

// Authentication implementation
Authentication& Authentication::instance() {
    static Authentication instance;
    return instance;
}

void Authentication::initialize(const AuthConfig& config) {
    std::lock_guard<std::mutex> lock(auth_mutex_);
    config_ = config;

    // Generate secret key if not provided
    if (config_.secret_key.empty()) {
        config_.secret_key = Security::instance().generate_token(32);
    }

    // Load user database
    load_user_database();

    initialized_ = true;
}

AuthToken Authentication::authenticate_basic(const std::string& username, const std::string& password) {
    if (!initialized_) {
        throw std::runtime_error("Authentication not initialized");
    }

    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = users_.find(username);
    if (it == users_.end()) {
        log_security_event("authentication_failed", "User not found: " + username);
        return AuthToken();
    }

    const auto& user = it->second;
    if (!user.is_active) {
        log_security_event("authentication_failed", "User inactive: " + username);
        return AuthToken();
    }

    // Check password
    if (!Security::instance().verify_password(password, user.salt, user.password_hash)) {
        log_security_event("authentication_failed", "Invalid password for user: " + username);

        // Update failed login attempts
        users_[username].failed_login_attempts++;
        if (users_[username].failed_login_attempts >= config_.max_failed_attempts) {
            users_[username].locked_until = std::chrono::system_clock::now() + std::chrono::minutes(30);
            log_security_event("account_locked", "User account locked: " + username);
        }

        return AuthToken();
    }

    // Check if account is locked
    if (user.locked_until > std::chrono::system_clock::now()) {
        log_security_event("authentication_failed", "Account locked: " + username);
        return AuthToken();
    }

    // Generate access token
    AuthToken access_token = generate_jwt_token(username, "access", std::chrono::hours(1));

    // Generate refresh token
    AuthToken refresh_token = generate_jwt_token(username, "refresh", std::chrono::days(30));

    // Update user info
    users_[username].last_login = std::chrono::system_clock::now();
    users_[username].failed_login_attempts = 0;
    users_[username].refresh_token = refresh_token.token;

    log_security_event("authentication_success", "User authenticated: " + username);

    return access_token;
}

AuthToken Authentication::authenticate_token(const std::string& token) {
    if (!initialized_) {
        throw std::runtime_error("Authentication not initialized");
    }

    try {
        // Parse JWT token
        auto parts = split_string(token, '.');
        if (parts.size() != 3) {
            return AuthToken();
        }

        // Decode payload
        std::string payload = base64_decode(parts[1]);
        auto json = nlohmann::json::parse(payload);

        // Verify token type
        if (json["type"] != "access") {
            return AuthToken();
        }

        // Check expiration
        auto expires_at = std::chrono::system_clock::from_time_t(json["exp"].get<time_t>());
        if (expires_at < std::chrono::system_clock::now()) {
            return AuthToken();
        }

        // Get username
        std::string username = json["sub"].get<std::string>();

        // Check if user exists and is active
        std::lock_guard<std::mutex> lock(auth_mutex_);
        auto it = users_.find(username);
        if (it == users_.end() || !it->second.is_active) {
            return AuthToken();
        }

        AuthToken auth_token;
        auth_token.token = token;
        auth_token.username = username;
        auth_token.expires_at = expires_at;
        auth_token.roles = json["roles"].get<std::vector<std::string>>();

        return auth_token;
    } catch (const std::exception&) {
        return AuthToken();
    }
}

AuthToken Authentication::refresh_token(const std::string& refresh_token) {
    if (!initialized_) {
        throw std::runtime_error("Authentication not initialized");
    }

    try {
        // Parse refresh token
        auto parts = split_string(refresh_token, '.');
        if (parts.size() != 3) {
            return AuthToken();
        }

        std::string payload = base64_decode(parts[1]);
        auto json = nlohmann::json::parse(payload);

        if (json["type"] != "refresh") {
            return AuthToken();
        }

        auto expires_at = std::chrono::system_clock::from_time_t(json["exp"].get<time_t>());
        if (expires_at < std::chrono::system_clock::now()) {
            return AuthToken();
        }

        std::string username = json["sub"].get<std::string>();

        std::lock_guard<std::mutex> lock(auth_mutex_);
        auto it = users_.find(username);
        if (it == users_.end() || !it->second.is_active) {
            return AuthToken();
        }

        // Check if refresh token matches
        if (it->second.refresh_token != refresh_token) {
            return AuthToken();
        }

        // Generate new access token
        return generate_jwt_token(username, "access", std::chrono::hours(1));
    } catch (const std::exception&) {
        return AuthToken();
    }
}

bool Authentication::validate_token(const std::string& token) {
    AuthToken auth_token = authenticate_token(token);
    return !auth_token.token.empty();
}

bool Authentication::revoke_token(const std::string& token) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    try {
        auto parts = split_string(token, '.');
        if (parts.size() != 3) {
            return false;
        }

        std::string payload = base64_decode(parts[1]);
        auto json = nlohmann::json::parse(payload);

        std::string jti = json["jti"].get<std::string>();
        revoked_tokens_[jti] = std::chrono::system_clock::now();

        return true;
    } catch (const std::exception&) {
        return false;
    }
}

bool Authentication::create_user(const std::string& username, const std::string& password,
                                const std::vector<std::string>& roles) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    if (users_.find(username) != users_.end()) {
        return false;
    }

    UserInfo user;
    user.username = username;
    user.salt = Security::instance().generate_token(16);
    user.password_hash = Security::instance().hash_password(password, user.salt);
    user.roles = roles;
    user.is_active = true;
    user.created_at = std::chrono::system_clock::now();

    users_[username] = user;

    save_user_database();

    log_security_event("user_created", "New user created: " + username);

    return true;
}

bool Authentication::update_user(const std::string& username, const std::map<std::string, std::string>& updates) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = users_.find(username);
    if (it == users_.end()) {
        return false;
    }

    for (const auto& [key, value] : updates) {
        if (key == "password") {
            it->second.salt = Security::instance().generate_token(16);
            it->second.password_hash = Security::instance().hash_password(value, it->second.salt);
        } else if (key == "roles") {
            // Parse roles from JSON
            try {
                auto json = nlohmann::json::parse(value);
                it->second.roles = json.get<std::vector<std::string>>();
            } catch (const std::exception&) {
                // Ignore invalid JSON
            }
        }
    }

    it->second.updated_at = std::chrono::system_clock::now();

    save_user_database();

    log_security_event("user_updated", "User updated: " + username);

    return true;
}

bool Authentication::delete_user(const std::string& username) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = users_.find(username);
    if (it == users_.end()) {
        return false;
    }

    users_.erase(it);

    save_user_database();

    log_security_event("user_deleted", "User deleted: " + username);

    return true;
}

bool Authentication::has_permission(const std::string& username, const std::string& permission) {
    std::lock_guard<std::mutex> lock(auth_mutex_);

    auto it = users_.find(username);
    if (it == users_.end() || !it->second.is_active) {
        return false;
    }

    // Check if any role has the required permission
    for (const auto& role : it->second.roles) {
        auto role_it = role_permissions_.find(role);
        if (role_it != role_permissions_.end()) {
            if (std::find(role_it->second.begin(), role_it->second.end(), permission) != role_it->second.end()) {
                return true;
            }
        }
    }

    return false;
}

AuthToken Authentication::generate_jwt_token(const std::string& username, const std::string& type,
                                           std::chrono::seconds expires_in) {
    nlohmann::json header = {
        {"alg", "HS256"},
        {"typ", "JWT"}
    };

    auto now = std::chrono::system_clock::now();
    auto expires_at = now + expires_in;

    nlohmann::json payload = {
        {"sub", username},
        {"iat", std::chrono::system_clock::to_time_t(now)},
        {"exp", std::chrono::system_clock::to_time_t(expires_at)},
        {"type", type},
        {"jti", Security::instance().generate_token(16)}
    };

    // Add user roles
    auto user_it = users_.find(username);
    if (user_it != users_.end()) {
        payload["roles"] = user_it->second.roles;
    }

    std::string header_encoded = base64_encode(header.dump());
    std::string payload_encoded = base64_encode(payload.dump());

    std::string signature_data = header_encoded + "." + payload_encoded;
    std::string signature = hmac_sha256(signature_data, config_.secret_key);

    std::string token = header_encoded + "." + payload_encoded + "." + signature;

    AuthToken auth_token;
    auth_token.token = token;
    auth_token.username = username;
    auth_token.expires_at = expires_at;

    if (user_it != users_.end()) {
        auth_token.roles = user_it->second.roles;
    }

    return auth_token;
}

std::string Authentication::hmac_sha256(const std::string& data, const std::string& key) {
    unsigned char hmac[EVP_MAX_MD_SIZE];
    unsigned int hmac_len;

    HMAC(EVP_sha256(), key.data(), key.size(),
         reinterpret_cast<const unsigned char*>(data.data()), data.size(),
         hmac, &hmac_len);

    std::string result;
    for (unsigned int i = 0; i < hmac_len; i++) {
        char hex[3];
        snprintf(hex, sizeof(hex), "%02x", hmac[i]);
        result += hex;
    }

    return result;
}

std::string Authentication::base64_encode(const std::string& data) {
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string result;
    for (size_t i = 0; i < data.size(); i += 3) {
        uint32_t buffer = (data[i] << 16) |
                         (i + 1 < data.size() ? data[i + 1] << 8 : 0) |
                         (i + 2 < data.size() ? data[i + 2] : 0);

        result += base64_chars[(buffer >> 18) & 0x3F];
        result += base64_chars[(buffer >> 12) & 0x3F];
        result += (i + 1 < data.size()) ? base64_chars[(buffer >> 6) & 0x3F] : '=';
        result += (i + 2 < data.size()) ? base64_chars[buffer & 0x3F] : '=';
    }

    return result;
}

std::string Authentication::base64_decode(const std::string& encoded) {
    static const std::string base64_chars =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::string result;
    std::vector<int> buffer(256, -1);

    for (int i = 0; i < 64; i++) {
        buffer[base64_chars[i]] = i;
    }

    for (size_t i = 0; i < encoded.size(); i += 4) {
        uint32_t buffer_value = buffer[static_cast<unsigned char>(encoded[i])] << 18;
        buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 1])] << 12;

        if (encoded[i + 2] != '=') {
            buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 2])] << 6;
        }

        if (encoded[i + 3] != '=') {
            buffer_value |= buffer[static_cast<unsigned char>(encoded[i + 3])];
        }

        result += static_cast<char>((buffer_value >> 16) & 0xFF);

        if (encoded[i + 2] != '=') {
            result += static_cast<char>((buffer_value >> 8) & 0xFF);
        }

        if (encoded[i + 3] != '=') {
            result += static_cast<char>(buffer_value & 0xFF);
        }
    }

    return result;
}

std::vector<std::string> Authentication::split_string(const std::string& str, char delimiter) {
    std::vector<std::string> result;
    std::stringstream ss(str);
    std::string token;

    while (std::getline(ss, token, delimiter)) {
        result.push_back(token);
    }

    return result;
}

void Authentication::load_user_database() {
    if (config_.user_database_path.empty()) {
        return;
    }

    try {
        std::ifstream file(config_.user_database_path);
        if (file.is_open()) {
            nlohmann::json json;
            file >> json;

            users_.clear();
            for (const auto& [username, user_json] : json.items()) {
                UserInfo user;
                user.username = username;
                user.password_hash = user_json["password_hash"].get<std::string>();
                user.salt = user_json["salt"].get<std::string>();
                user.roles = user_json["roles"].get<std::vector<std::string>>();
                user.is_active = user_json["is_active"].get<bool>();
                user.failed_login_attempts = user_json["failed_login_attempts"].get<int>();

                // Parse timestamps
                if (user_json.contains("created_at")) {
                    user.created_at = std::chrono::system_clock::from_time_t(user_json["created_at"].get<time_t>());
                }
                if (user_json.contains("last_login")) {
                    user.last_login = std::chrono::system_clock::from_time_t(user_json["last_login"].get<time_t>());
                }
                if (user_json.contains("locked_until")) {
                    user.locked_until = std::chrono::system_clock::from_time_t(user_json["locked_until"].get<time_t>());
                }

                users_[username] = user;
            }
        }
    } catch (const std::exception&) {
        // Ignore errors during database loading
    }
}

void Authentication::save_user_database() {
    if (config_.user_database_path.empty()) {
        return;
    }

    try {
        nlohmann::json json;
        for (const auto& [username, user] : users_) {
            nlohmann::json user_json;
            user_json["password_hash"] = user.password_hash;
            user_json["salt"] = user.salt;
            user_json["roles"] = user.roles;
            user_json["is_active"] = user.is_active;
            user_json["failed_login_attempts"] = user.failed_login_attempts;
            user_json["created_at"] = std::chrono::system_clock::to_time_t(user.created_at);
            user_json["last_login"] = std::chrono::system_clock::to_time_t(user.last_login);
            user_json["locked_until"] = std::chrono::system_clock::to_time_t(user.locked_until);

            json[username] = user_json;
        }

        std::ofstream file(config_.user_database_path);
        file << json.dump(4);
    } catch (const std::exception&) {
        // Ignore errors during database saving
    }
}

void Authentication::log_security_event(const std::string& event_type, const std::string& description) {
    SecurityAuditLogger::instance().log_event({
        event_type,
        description,
        "authentication",
        "",
        {},
        std::chrono::system_clock::now()
    });
}

// SessionManager implementation
SessionManager& SessionManager::instance() {
    static SessionManager instance;
    return instance;
}

void SessionManager::initialize(std::chrono::seconds session_timeout) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);
    session_timeout_ = session_timeout;

    // Start cleanup thread
    running_ = true;
    cleanup_thread_ = std::thread(&SessionManager::cleanup_worker, this);
}

void SessionManager::shutdown() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    running_ = false;
    if (cleanup_thread_.joinable()) {
        cleanup_thread_.join();
    }
}

std::string SessionManager::create_session(const std::string& user_id, const std::map<std::string, std::string>& metadata) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    std::string session_id = Security::instance().generate_token(32);

    Session session;
    session.session_id = session_id;
    session.user_id = user_id;
    session.metadata = metadata;
    session.created_at = std::chrono::system_clock::now();
    session.last_activity = session.created_at;
    session.expires_at = session.created_at + session_timeout_;

    sessions_[session_id] = session;

    return session_id;
}

bool SessionManager::validate_session(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto it = sessions_.find(session_id);
    if (it == sessions_.end()) {
        return false;
    }

    if (it->second.expires_at < std::chrono::system_clock::now()) {
        sessions_.erase(it);
        return false;
    }

    // Update last activity
    it->second.last_activity = std::chrono::system_clock::now();

    return true;
}

bool SessionManager::update_session(const std::string& session_id, const std::map<std::string, std::string>& metadata) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto it = sessions_.find(session_id);
    if (it == sessions_.end()) {
        return false;
    }

    if (it->second.expires_at < std::chrono::system_clock::now()) {
        sessions_.erase(it);
        return false;
    }

    it->second.metadata = metadata;
    it->second.last_activity = std::chrono::system_clock::now();

    return true;
}

bool SessionManager::remove_session(const std::string& session_id) {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto it = sessions_.find(session_id);
    if (it == sessions_.end()) {
        return false;
    }

    sessions_.erase(it);
    return true;
}

std::vector<Session> SessionManager::get_active_sessions() const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    std::vector<Session> active_sessions;
    auto now = std::chrono::system_clock::now();

    for (const auto& [session_id, session] : sessions_) {
        if (session.expires_at > now) {
            active_sessions.push_back(session);
        }
    }

    return active_sessions;
}

std::vector<Session> SessionManager::get_user_sessions(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    std::vector<Session> user_sessions;
    auto now = std::chrono::system_clock::now();

    for (const auto& [session_id, session] : sessions_) {
        if (session.user_id == user_id && session.expires_at > now) {
            user_sessions.push_back(session);
        }
    }

    return user_sessions;
}

void SessionManager::cleanup_expired_sessions() {
    std::lock_guard<std::mutex> lock(sessions_mutex_);

    auto now = std::chrono::system_clock::now();
    auto it = sessions_.begin();

    while (it != sessions_.end()) {
        if (it->second.expires_at < now) {
            it = sessions_.erase(it);
        } else {
            ++it;
        }
    }
}

void SessionManager::cleanup_worker() {
    while (running_) {
        std::this_thread::sleep_for(std::chrono::minutes(5));
        cleanup_expired_sessions();
    }
}

// SecurityAuditLogger implementation
SecurityAuditLogger& SecurityAuditLogger::instance() {
    static SecurityAuditLogger instance;
    return instance;
}

void SecurityAuditLogger::initialize(const AuditConfig& config) {
    std::lock_guard<std::mutex> lock(logger_mutex_);
    config_ = config;

    if (config_.enable_file_logging && !config_.log_file_path.empty()) {
        log_file_.open(config_.log_file_path, std::ios::app);
    }
}

void SecurityAuditLogger::log_event(const SecurityEvent& event) {
    std::lock_guard<std::mutex> lock(logger_mutex_);

    // Add timestamp if not provided
    SecurityEvent log_event = event;
    if (log_event.timestamp == std::chrono::system_clock::time_point{}) {
        log_event.timestamp = std::chrono::system_clock::now();
    }

    // Add to in-memory log
    event_log_.push_back(log_event);

    // Trim log if it gets too large
    if (event_log_.size() > config_.max_log_entries) {
        event_log_.erase(event_log_.begin());
    }

    // Log to file if enabled
    if (config_.enable_file_logging && log_file_.is_open()) {
        log_file_ << format_event(log_event) << std::endl;
    }

    // Log to console if enabled
    if (config_.enable_console_logging) {
        std::cout << format_event(log_event) << std::endl;
    }

    // Call event callback if set
    if (event_callback_) {
        event_callback_(log_event);
    }
}

std::vector<SecurityEvent> SecurityAuditLogger::get_events(const std::chrono::system_clock::time_point& start,
                                                            const std::chrono::system_clock::time_point& end) const {
    std::lock_guard<std::mutex> lock(logger_mutex_);

    std::vector<SecurityEvent> result;
    for (const auto& event : event_log_) {
        if (event.timestamp >= start && event.timestamp <= end) {
            result.push_back(event);
        }
    }

    return result;
}

std::vector<SecurityEvent> SecurityAuditLogger::get_events_by_type(const std::string& event_type) const {
    std::lock_guard<std::mutex> lock(logger_mutex_);

    std::vector<SecurityEvent> result;
    for (const auto& event : event_log_) {
        if (event.event_type == event_type) {
            result.push_back(event);
        }
    }

    return result;
}

std::vector<SecurityEvent> SecurityAuditLogger::get_events_by_user(const std::string& user_id) const {
    std::lock_guard<std::mutex> lock(logger_mutex_);

    std::vector<SecurityEvent> result;
    for (const auto& event : event_log_) {
        if (event.user_id == user_id) {
            result.push_back(event);
        }
    }

    return result;
}

void SecurityAuditLogger::set_event_callback(EventCallback callback) {
    std::lock_guard<std::mutex> lock(logger_mutex_);
    event_callback_ = callback;
}

std::string SecurityAuditLogger::format_event(const SecurityEvent& event) {
    std::stringstream ss;

    auto time_t = std::chrono::system_clock::to_time_t(event.timestamp);
    ss << std::put_time(std::localtime(&time_t), "%Y-%m-%d %H:%M:%S") << " ";

    ss << "[" << event.event_type << "] ";
    ss << event.description;

    if (!event.user_id.empty()) {
        ss << " (User: " << event.user_id << ")";
    }

    if (!event.source.empty()) {
        ss << " (Source: " << event.source << ")";
    }

    return ss.str();
}

} // namespace turbo_snail::security