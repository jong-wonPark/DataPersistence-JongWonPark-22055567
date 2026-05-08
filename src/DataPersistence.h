#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>
#include <nlohmann/json.hpp>

using json = nlohmann::json;
namespace fs = std::filesystem;

// ─── 상태 상수 ────────────────────────────────────────────────────

struct OrderStatus {
    static constexpr const char* PENDING     = "pending";      // 주문 접수
    static constexpr const char* IN_PROGRESS = "in_progress";  // 생산 진행 중
    static constexpr const char* SHIPPED     = "shipped";      // 출하 완료
    static constexpr const char* CANCELLED   = "cancelled";    // 취소
};

struct ProductionStatus {
    static constexpr const char* WAITING       = "waiting";        // 생산 대기
    static constexpr const char* IN_PRODUCTION = "in_production";  // 생산 중
};

// ─── 재고 현황 구조체 ─────────────────────────────────────────────

struct StockInfo {
    int         quantity     = 0;
    std::string unit         = "EA";
    std::string last_updated;
};

struct InventoryItem {
    std::string sample_id;
    std::string sample_name;
    double      avg_production_time_hours = 0.0;
    double      yield_rate               = 0.0;   // 0.0 ~ 1.0
    StockInfo   current_stock;
};

// ─── 주문 목록 구조체 ─────────────────────────────────────────────

struct CustomerInfo {
    std::string customer_id;
    std::string company_name;
    std::string contact_person;
    std::string contact_email;
    std::string contact_phone;
};

struct Order {
    std::string  order_number;
    std::string  sample_id;
    std::string  sample_name;
    int          order_quantity = 0;
    CustomerInfo customer;
    std::string  order_date;
    std::string  status;
};

// ─── 생산 현황 구조체 ─────────────────────────────────────────────

struct ProductionItem {
    std::string production_id;
    std::string sample_id;
    std::string sample_name;
    std::string order_number;
    int         planned_quantity     = 0;
    std::string status;
    std::string queued_at;
    std::string started_at;            // 미시작: 빈 문자열
    std::string estimated_completion;  // 미설정: 빈 문자열
    int         progress_pct         = 0;
};

// ─── JSON 직렬화 선언 ─────────────────────────────────────────────

void to_json(json& j, const StockInfo& s);
void from_json(const json& j, StockInfo& s);

void to_json(json& j, const InventoryItem& item);
void from_json(const json& j, InventoryItem& item);

void to_json(json& j, const CustomerInfo& c);
void from_json(const json& j, CustomerInfo& c);

void to_json(json& j, const Order& o);
void from_json(const json& j, Order& o);

void to_json(json& j, const ProductionItem& p);
void from_json(const json& j, ProductionItem& p);


// ═══════════════════════════════════════════════════════════════════
// InventoryManager  —  재고 현황 CRUD
// ═══════════════════════════════════════════════════════════════════

class InventoryManager {
public:
    explicit InventoryManager(fs::path file_path);

    // ── Create ────────────────────────────────────────────────────
    InventoryItem add(const std::string& sample_id,
                      const std::string& sample_name,
                      double avg_production_time_hours,
                      double yield_rate,
                      int    quantity,
                      const std::string& unit = "EA");

    // ── Read ──────────────────────────────────────────────────────
    std::vector<InventoryItem>    get_all() const;
    std::optional<InventoryItem>  get_by_id(const std::string& sample_id) const;

    // ── Update ────────────────────────────────────────────────────
    // delta > 0: 입고 / delta < 0: 출고
    InventoryItem update_stock(const std::string& sample_id, int delta);
    InventoryItem update_info (const std::string& sample_id,
                               std::optional<std::string> sample_name               = std::nullopt,
                               std::optional<double>      avg_production_time_hours = std::nullopt,
                               std::optional<double>      yield_rate                = std::nullopt);

    // ── Delete ────────────────────────────────────────────────────
    void remove(const std::string& sample_id);

private:
    fs::path file_path_;
    json load() const;
    void save(const json& data) const;
};


// ═══════════════════════════════════════════════════════════════════
// OrderManager  —  주문 목록 CRUD
// ═══════════════════════════════════════════════════════════════════

class OrderManager {
public:
    explicit OrderManager(fs::path file_path);

    // ── Create ────────────────────────────────────────────────────
    Order add(const std::string& sample_id,
              const std::string& sample_name,
              int                order_quantity,
              const std::string& customer_id,
              const std::string& company_name,
              const std::string& contact_person,
              const std::string& contact_email,
              const std::string& contact_phone);

    // ── Read ──────────────────────────────────────────────────────
    std::vector<Order>    get_all() const;
    std::optional<Order>  get_by_order_number(const std::string& order_number) const;
    std::vector<Order>    get_by_sample_id   (const std::string& sample_id)    const;
    std::vector<Order>    get_by_status      (const std::string& status)       const;

    // ── Update ────────────────────────────────────────────────────
    Order update_status(const std::string& order_number, const std::string& status);

    // ── Delete ────────────────────────────────────────────────────
    void remove(const std::string& order_number);

private:
    fs::path file_path_;
    json load() const;
    void save(const json& data) const;
    std::string new_order_number(const json& orders_arr) const;
};


// ═══════════════════════════════════════════════════════════════════
// ProductionManager  —  생산 현황 CRUD
// ═══════════════════════════════════════════════════════════════════

class ProductionManager {
public:
    explicit ProductionManager(fs::path file_path);

    // ── Create ────────────────────────────────────────────────────
    ProductionItem enqueue(const std::string& sample_id,
                           const std::string& sample_name,
                           const std::string& order_number,
                           int planned_quantity);

    // ── Read ──────────────────────────────────────────────────────
    std::vector<ProductionItem>   get_all()          const;
    std::optional<ProductionItem> get_by_id         (const std::string& production_id) const;
    std::vector<ProductionItem>   get_by_status     (const std::string& status)        const;
    std::vector<ProductionItem>   get_by_sample_id  (const std::string& sample_id)     const;

    // ── Update ────────────────────────────────────────────────────
    ProductionItem start          (const std::string& production_id,
                                   const std::string& estimated_completion);
    ProductionItem update_progress(const std::string& production_id, int progress_pct);
    // 완료 처리: 생산 현황 목록에서 제거 후 반환
    ProductionItem complete       (const std::string& production_id);

    // ── Delete ────────────────────────────────────────────────────
    // 대기 상태 항목만 취소 가능
    void cancel(const std::string& production_id);

private:
    fs::path file_path_;
    json load() const;
    void save(const json& data) const;
    std::string new_production_id(const json& prod_arr) const;
};
