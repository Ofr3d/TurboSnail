/**
 * @file monetization.hpp
 * @brief Monetization and licensing framework for marketplace
 *
 * This file implements the monetization system which handles payment processing,
 * licensing, revenue distribution, and financial management for the marketplace.
 */

#ifndef TURBOSNAIL_MONETIZATION_HPP
#define TURBOSNAIL_MONETIZATION_HPP

#include "marketplace_web_interface.hpp"
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include <functional>
#include <chrono>

namespace turbo_snail {
namespace marketplace {

/**
 * @brief License type enumeration
 */
enum class LicenseType {
    FREE,
    TRIAL,
    PERSONAL,
    COMMERCIAL,
    ENTERPRISE,
    EDUCATIONAL,
    OPEN_SOURCE,
    CUSTOM
};

/**
 * @brief Payment method enumeration
 */
enum class PaymentMethod {
    CREDIT_CARD,
    PAYPAL,
    STRIPE,
    BANK_TRANSFER,
    CRYPTO,
    APP_STORE,
    PLAY_STORE,
    GIFT_CARD
};

/**
 * @brief Subscription plan
 */
struct SubscriptionPlan {
    std::string id;
    std::string name;
    std::string description;
    double price;
    std::string currency;
    std::string billing_cycle; // "monthly", "yearly", "lifetime"
    int trial_days;
    std::vector<std::string> features;
    std::vector<std::string> limitations;
    bool is_popular;
    bool is_recommended;
    std::string created_at;
    std::string updated_at;
};

/**
 * @brief License key structure
 */
struct LicenseKey {
    std::string key;
    std::string plugin_id;
    std::string user_id;
    LicenseType license_type;
    std::string subscription_plan_id;
    std::string issued_at;
    std::string expires_at;
    std::string hardware_fingerprint;
    int max_activations;
    int current_activations;
    bool is_active;
    bool is_expired;
    std::string metadata;
};

/**
 * @brief Payment transaction
 */
struct PaymentTransaction {
    std::string id;
    std::string transaction_id; // External payment processor ID
    std::string user_id;
    std::string plugin_id;
    double amount;
    std::string currency;
    PaymentMethod payment_method;
    std::string status; // "pending", "completed", "failed", "refunded", "disputed"
    std::string created_at;
    std::string completed_at;
    std::string failure_reason;
    double fee_amount;
    double net_amount;
    std::string receipt_url;
    std::unordered_map<std::string, std::string> payment_data;
};

/**
 * @brief Revenue share configuration
 */
struct RevenueShare {
    std::string id;
    std::string developer_id;
    std::string plugin_id;
    double developer_percentage;
    double marketplace_percentage;
    double tax_percentage;
    std::string effective_from;
    std::string effective_to;
    bool is_active;
    std::string created_at;
};

/**
 * @brief Payout information
 */
struct Payout {
    std::string id;
    std::string developer_id;
    double amount;
    std::string currency;
    std::string status; // "pending", "processing", "completed", "failed"
    std::string period_start;
    std::string period_end;
    std::string requested_at;
    std::string processed_at;
    std::string payment_method;
    std::string payment_details;
    std::string transaction_id;
    double fee_amount;
    std::string failure_reason;
};

/**
 * @brief Tax configuration
 */
struct TaxConfiguration {
    std::string country_code;
    std::string region_code;
    std::string tax_name;
    double tax_rate;
    bool is_inclusive;
    std::string tax_id;
    std::string effective_from;
    std::string effective_to;
    bool is_active;
};

/**
 * @brief Discount code
 */
struct DiscountCode {
    std::string code;
    std::string description;
    double discount_percentage;
    double fixed_amount;
    std::string currency;
    std::string plugin_id; // Empty for global discount
    std::string user_id; // Empty for public discount
    int max_uses;
    int current_uses;
    std::string expires_at;
    bool is_active;
    std::string created_at;
    std::vector<std::string> applicable_plans;
};

/**
 * @brief Monetization and licensing framework
 */
class MonetizationFramework {
public:
    static MonetizationFramework& getInstance();

    // Framework lifecycle
    bool initialize(const std::string& config_path = "");
    void shutdown();
    bool isInitialized() const;

    // License management
    std::string generateLicenseKey(const std::string& plugin_id, const std::string& user_id, LicenseType license_type);
    bool validateLicenseKey(const std::string& license_key, const std::string& plugin_id);
    bool activateLicense(const std::string& license_key, const std::string& hardware_fingerprint);
    bool deactivateLicense(const std::string& license_key, const std::string& hardware_fingerprint);
    LicenseKey getLicenseInfo(const std::string& license_key);
    std::vector<LicenseKey> getUserLicenses(const std::string& user_id);
    std::vector<LicenseKey> getPluginLicenses(const std::string& plugin_id);
    bool revokeLicense(const std::string& license_key);
    bool extendLicense(const std::string& license_key, int days);
    bool upgradeLicense(const std::string& license_key, LicenseType new_type);

    // Subscription management
    bool createSubscription(const std::string& user_id, const std::string& plan_id, const std::string& plugin_id);
    bool cancelSubscription(const std::string& subscription_id);
    bool updateSubscription(const std::string& subscription_id, const std::string& new_plan_id);
    bool pauseSubscription(const std::string& subscription_id, int days);
    bool resumeSubscription(const std::string& subscription_id);
    std::vector<SubscriptionPlan> getSubscriptionPlans(const std::string& plugin_id = "");
    SubscriptionPlan getSubscriptionPlan(const std::string& plan_id);
    bool validateSubscription(const std::string& user_id, const std::string& plugin_id);

    // Payment processing
    std::string initiatePayment(const std::string& user_id, const std::string& plugin_id, double amount, PaymentMethod method);
    bool completePayment(const std::string& payment_id, const std::unordered_map<std::string, std::string>& payment_data);
    bool refundPayment(const std::string& transaction_id, double amount, const std::string& reason);
    PaymentTransaction getTransaction(const std::string& transaction_id);
    std::vector<PaymentTransaction> getUserTransactions(const std::string& user_id);
    std::vector<PaymentTransaction> getPluginTransactions(const std::string& plugin_id);
    std::vector<PaymentTransaction> getTransactionHistory(const std::string& user_id, const std::string& start_date, const std::string& end_date);

    // Revenue management
    RevenueShare getRevenueShare(const std::string& developer_id, const std::string& plugin_id);
    bool setRevenueShare(const std::string& developer_id, const std::string& plugin_id, double developer_percentage);
    double calculateDeveloperRevenue(const std::string& plugin_id, double amount);
    double calculateMarketplaceRevenue(const std::string& plugin_id, double amount);
    double calculateTaxAmount(const std::string& country_code, double amount);
    std::unordered_map<std::string, double> getDeveloperRevenue(const std::string& developer_id, const std::string& period);
    std::unordered_map<std::string, double> getMarketplaceRevenue(const std::string& period);

    // Payout management
    std::string requestPayout(const std::string& developer_id, double amount);
    bool approvePayout(const std::string& payout_id);
    bool rejectPayout(const std::string& payout_id, const std::string& reason);
    bool processPayout(const std::string& payout_id);
    Payout getPayout(const std::string& payout_id);
    std::vector<Payout> getDeveloperPayouts(const std::string& developer_id);
    std::vector<Payout> getPendingPayouts();
    std::vector<Payout> getPayoutHistory(const std::string& developer_id);

    // Discount management
    bool createDiscountCode(const DiscountCode& discount);
    bool validateDiscountCode(const std::string& code, const std::string& user_id, const std::string& plugin_id);
    bool applyDiscountCode(const std::string& code, double& amount);
    bool deactivateDiscountCode(const std::string& code);
    std::vector<DiscountCode> getActiveDiscountCodes();
    std::vector<DiscountCode> getPluginDiscountCodes(const std::string& plugin_id);

    // Tax management
    bool configureTax(const TaxConfiguration& config);
    double getTaxRate(const std::string& country_code, const std::string& region_code = "");
    TaxConfiguration getTaxConfiguration(const std::string& country_code);
    std::vector<TaxConfiguration> getAllTaxConfigurations();
    bool updateTaxRates();

    // Analytics and reporting
    std::unordered_map<std::string, double> getRevenueAnalytics(const std::string& period);
    std::unordered_map<std::string, int> getSalesAnalytics(const std::string& period);
    std::unordered_map<std::string, double> getTaxAnalytics(const std::string& period);
    std::unordered_map<std::string, int> getLicenseAnalytics(const std::string& period);
    std::string generateRevenueReport(const std::string& developer_id, const std::string& period);
    std::string generateTaxReport(const std::string& period);

    // Integration with payment processors
    bool configureStripe(const std::string& api_key, const std::string& webhook_secret);
    bool configurePayPal(const std::string& client_id, const std::string& client_secret);
    bool handleStripeWebhook(const std::string& payload, const std::string& signature);
    bool handlePayPalWebhook(const std::string& payload);

    // Configuration
    void setMonetizationConfig(const std::string& key, const std::string& value);
    std::string getMonetizationConfig(const std::string& key) const;
    bool loadMonetizationConfig(const std::string& config_path);
    bool saveMonetizationConfig(const std::string& config_path) const;

    // Event callbacks
    void setPaymentCompletedCallback(std::function<void(const PaymentTransaction&)> callback);
    void setLicenseIssuedCallback(std::function<void(const LicenseKey&)> callback);
    void setSubscriptionCreatedCallback(std::function<void(const std::string&, const std::string&)> callback);
    void setPayoutProcessedCallback(std::function<void(const Payout&)> callback);

private:
    MonetizationFramework();
    ~MonetizationFramework();
    MonetizationFramework(const MonetizationFramework&) = delete;
    MonetizationFramework& operator=(const MonetizationFramework&) = delete;

    // License key generation and validation
    std::string generateSecureKey();
    bool verifyKeySignature(const std::string& key);
    std::string extractKeyData(const std::string& key);
    bool isKeyExpired(const LicenseKey& license);
    bool isKeyValidForHardware(const LicenseKey& license, const std::string& hardware_fingerprint);
    std::string calculateHardwareFingerprint();

    // Payment processing
    bool processStripePayment(const std::string& payment_id, const std::unordered_map<std::string, std::string>& payment_data);
    bool processPayPalPayment(const std::string& payment_id, const std::unordered_map<std::string, std::string>& payment_data);
    bool validatePaymentData(const std::unordered_map<std::string, std::string>& payment_data);
    std::string generateTransactionId();

    // Revenue calculation
    double calculatePlatformFee(double amount);
    double calculatePaymentProcessorFee(double amount, PaymentMethod method);
    double applyTax(double amount, const std::string& country_code);
    bool applyRevenueShare(double amount, const std::string& plugin_id, double& developer_share, double& platform_share);

    // Payout processing
    bool processStripePayout(const Payout& payout);
    bool processPayPalPayout(const Payout& payout);
    bool processBankTransferPayout(const Payout& payout);
    bool validatePayoutData(const Payout& payout);
    std::string generatePayoutId();

    // Tax calculation
    double calculateVAT(double amount, const std::string& country_code);
    double calculateSalesTax(double amount, const std::string& country_code, const std::string& region_code);
    bool isTaxExempt(const std::string& user_id);
    std::string detectCountryFromIP(const std::string& ip_address);

    // Data persistence
    bool loadLicenseData();
    bool saveLicenseData();
    bool loadTransactionData();
    bool saveTransactionData();
    bool loadSubscriptionData();
    bool saveSubscriptionData();
    bool loadPayoutData();
    bool savePayoutData();

    // Analytics
    std::unordered_map<std::string, double> generateRevenueData(const std::string& period);
    std::unordered_map<std::string, int> generateSalesData(const std::string& period);
    std::unordered_map<std::string, double> generateTaxData(const std::string& period);
    std::unordered_map<std::string, int> generateLicenseData(const std::string& period);

    // Utility functions
    std::string getCurrentTimestamp() const;
    std::string formatCurrency(double amount, const std::string& currency) const;
    bool validateEmail(const std::string& email) const;
    bool validateCurrency(const std::string& currency) const;
    std::string encryptData(const std::string& data) const;
    std::string decryptData(const std::string& encrypted_data) const;
    std::string hashData(const std::string& data) const;

    // Scheduled operations
    bool processExpiredLicenses();
    bool processSubscriptionRenewals();
    bool processPendingPayouts();
    bool generateMonthlyReports();
    bool updateExchangeRates();

    // Threading
    std::unique_ptr<std::thread> m_processing_thread;
    std::condition_variable m_processing_cv;
    mutable std::mutex m_mutex;
    mutable std::mutex m_license_mutex;
    mutable std::mutex m_transaction_mutex;
    mutable std::mutex m_payout_mutex;

    // Framework state
    bool m_initialized = false;
    std::filesystem::path m_config_path;
    std::filesystem::path m_data_path;

    // Payment processor configuration
    std::string m_stripe_api_key;
    std::string m_stripe_webhook_secret;
    std::string m_paypal_client_id;
    std::string m_paypal_client_secret;

    // Data storage
    std::unordered_map<std::string, LicenseKey> m_licenses;
    std::unordered_map<std::string, PaymentTransaction> m_transactions;
    std::unordered_map<std::string, SubscriptionPlan> m_subscription_plans;
    std::unordered_map<std::string, Payout> m_payouts;
    std::unordered_map<std::string, RevenueShare> m_revenue_shares;
    std::unordered_map<std::string, DiscountCode> m_discount_codes;
    std::unordered_map<std::string, TaxConfiguration> m_tax_configurations;
    std::unordered_map<std::string, std::string> m_configuration;

    // Processing queue
    std::vector<std::string> m_payment_queue;
    std::vector<std::string> m_payout_queue;
    bool m_processing_running = false;
    bool m_shutdown_requested = false;

    // Exchange rates
    std::unordered_map<std::string, double> m_exchange_rates;
    std::string m_last_exchange_rate_update;

    // Callbacks
    std::function<void(const PaymentTransaction&)> m_payment_completed_callback;
    std::function<void(const LicenseKey&)> m_license_issued_callback;
    std::function<void(const std::string&, const std::string&)> m_subscription_created_callback;
    std::function<void(const Payout&)> m_payout_processed_callback;

    // Constants
    static constexpr double DEFAULT_MARKETPLACE_FEE_PERCENTAGE = 30.0;
    static constexpr double DEFAULT_PAYMENT_PROCESSOR_FEE_PERCENTAGE = 2.9;
    static constexpr int LICENSE_KEY_LENGTH = 32;
    static constexpr int MAX_LICENSE_ACTIVATIONS = 5;
    static constexpr int MINIMUM_PAYOUT_AMOUNT = 50.0;
    static constexpr int PAYOUT_PROCESSING_INTERVAL_HOURS = 24;
    static constexpr int LICENSE_RENEWAL_CHECK_INTERVAL_HOURS = 6;
    static constexpr int EXCHANGE_RATE_UPDATE_INTERVAL_HOURS = 24;
};

} // namespace marketplace
} // namespace turbo_snail

#endif // TURBOSNAIL_MONETIZATION_HPP