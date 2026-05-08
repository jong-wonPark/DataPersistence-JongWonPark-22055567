#include "DataPersistence.h"

#include <algorithm>
#include <chrono>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

// ─── 내부 유틸리티 ────────────────────────────────────────────────

static std::string now_iso() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y-%m-%dT%H:%M:%S");
    return oss.str();
}

static std::string today_str() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm_buf{};
#ifdef _WIN32
    localtime_s(&tm_buf, &t);
#else
    localtime_r(&t, &tm_buf);
#endif
    std::ostringstream oss;
    oss << std::put_time(&tm_buf, "%Y%m%d");
    return oss.str();
}

static json load_file(const fs::path& path) {
    if (!fs::exists(path)) return json::object();
    std::ifstream f(path, std::ios::in);
    if (!f.is_open())
        throw std::runtime_error("Cannot open file: " + path.string());
    json j;
    f >> j;
    return j;
}

static void save_file(const fs::path& path, const json& data) {
    fs::create_directories(path.parent_path());
    std::ofstream f(path, std::ios::out | std::ios::trunc);
    if (!f.is_open())
        throw std::runtime_error("Cannot save file: " + path.string());
    f << std::setw(2) << data;
}

// ─── JSON 직렬화 구현 ─────────────────────────────────────────────

void to_json(json& j, const StockInfo& s) {
    j = {{"quantity", s.quantity}, {"unit", s.unit}, {"last_updated", s.last_updated}};
}
void from_json(const json& j, StockInfo& s) {
    j.at("quantity").get_to(s.quantity);
    j.at("unit").get_to(s.unit);
    j.at("last_updated").get_to(s.last_updated);
}

void to_json(json& j, const InventoryItem& item) {
    j = {
        {"sample_id",                 item.sample_id},
        {"sample_name",               item.sample_name},
        {"avg_production_time_hours", item.avg_production_time_hours},
        {"yield_rate",                item.yield_rate},
        {"current_stock",             item.current_stock}
    };
}
void from_json(const json& j, InventoryItem& item) {
    j.at("sample_id").get_to(item.sample_id);
    j.at("sample_name").get_to(item.sample_name);
    j.at("avg_production_time_hours").get_to(item.avg_production_time_hours);
    j.at("yield_rate").get_to(item.yield_rate);
    j.at("current_stock").get_to(item.current_stock);
}

void to_json(json& j, const CustomerInfo& c) {
    j = {
        {"customer_id",    c.customer_id},
        {"company_name",   c.company_name},
        {"contact_person", c.contact_person},
        {"contact_email",  c.contact_email},
        {"contact_phone",  c.contact_phone}
    };
}
void from_json(const json& j, CustomerInfo& c) {
    j.at("customer_id").get_to(c.customer_id);
    j.at("company_name").get_to(c.company_name);
    j.at("contact_person").get_to(c.contact_person);
    j.at("contact_email").get_to(c.contact_email);
    j.at("contact_phone").get_to(c.contact_phone);
}

void to_json(json& j, const Order& o) {
    j = {
        {"order_number",   o.order_number},
        {"sample_id",      o.sample_id},
        {"sample_name",    o.sample_name},
        {"order_quantity", o.order_quantity},
        {"customer",       o.customer},
        {"order_date",     o.order_date},
        {"status",         o.status}
    };
}
void from_json(const json& j, Order& o) {
    j.at("order_number").get_to(o.order_number);
    j.at("sample_id").get_to(o.sample_id);
    j.at("sample_name").get_to(o.sample_name);
    j.at("order_quantity").get_to(o.order_quantity);
    j.at("customer").get_to(o.customer);
    j.at("order_date").get_to(o.order_date);
    j.at("status").get_to(o.status);
}

void to_json(json& j, const ProductionItem& p) {
    j = {
        {"production_id",        p.production_id},
        {"sample_id",            p.sample_id},
        {"sample_name",          p.sample_name},
        {"order_number",         p.order_number},
        {"planned_quantity",     p.planned_quantity},
        {"status",               p.status},
        {"queued_at",            p.queued_at},
        {"started_at",           p.started_at.empty()           ? json(nullptr) : json(p.started_at)},
        {"estimated_completion", p.estimated_completion.empty() ? json(nullptr) : json(p.estimated_completion)},
        {"progress_pct",         p.progress_pct}
    };
}
void from_json(const json& j, ProductionItem& p) {
    j.at("production_id").get_to(p.production_id);
    j.at("sample_id").get_to(p.sample_id);
    j.at("sample_name").get_to(p.sample_name);
    j.at("order_number").get_to(p.order_number);
    j.at("planned_quantity").get_to(p.planned_quantity);
    j.at("status").get_to(p.status);
    j.at("queued_at").get_to(p.queued_at);
    j.at("progress_pct").get_to(p.progress_pct);

    const auto& sa = j.at("started_at");
    p.started_at = sa.is_null() ? "" : sa.get<std::string>();

    const auto& ec = j.at("estimated_completion");
    p.estimated_completion = ec.is_null() ? "" : ec.get<std::string>();
}


// ═══════════════════════════════════════════════════════════════════
// InventoryManager
// ═══════════════════════════════════════════════════════════════════

InventoryManager::InventoryManager(fs::path file_path)
    : file_path_(std::move(file_path)) {}

json InventoryManager::load() const {
    json data = load_file(file_path_);
    if (!data.contains("inventory")) data["inventory"] = json::array();
    return data;
}
void InventoryManager::save(const json& data) const { save_file(file_path_, data); }

// Create
InventoryItem InventoryManager::add(
    const std::string& sample_id,
    const std::string& sample_name,
    double avg_production_time_hours,
    double yield_rate,
    int    quantity,
    const std::string& unit)
{
    if (get_by_id(sample_id).has_value())
        throw std::invalid_argument("Duplicate sample_id: " + sample_id);
    if (yield_rate < 0.0 || yield_rate > 1.0)
        throw std::invalid_argument("yield_rate must be between 0.0 and 1.0.");

    InventoryItem item;
    item.sample_id                 = sample_id;
    item.sample_name               = sample_name;
    item.avg_production_time_hours = avg_production_time_hours;
    item.yield_rate                = yield_rate;
    item.current_stock             = {quantity, unit, now_iso()};

    json data = load();
    data["inventory"].push_back(item);
    save(data);
    return item;
}

// Read
std::vector<InventoryItem> InventoryManager::get_all() const {
    return load()["inventory"].get<std::vector<InventoryItem>>();
}
std::optional<InventoryItem> InventoryManager::get_by_id(const std::string& sample_id) const {
    for (const auto& item : get_all())
        if (item.sample_id == sample_id) return item;
    return std::nullopt;
}

// Update
InventoryItem InventoryManager::update_stock(const std::string& sample_id, int delta) {
    json data = load();
    for (auto& j_item : data["inventory"]) {
        if (j_item["sample_id"] == sample_id) {
            int cur = j_item["current_stock"]["quantity"].get<int>();
            int nxt = cur + delta;
            if (nxt < 0)
                throw std::runtime_error(
                    "Insufficient stock: current " + std::to_string(cur)
                    + "EA, requested " + std::to_string(std::abs(delta)) + "EA");
            j_item["current_stock"]["quantity"]     = nxt;
            j_item["current_stock"]["last_updated"] = now_iso();
            save(data);
            return j_item.get<InventoryItem>();
        }
    }
    throw std::out_of_range("Unknown sample_id: " + sample_id);
}

InventoryItem InventoryManager::update_info(
    const std::string& sample_id,
    std::optional<std::string> sample_name,
    std::optional<double>      avg_production_time_hours,
    std::optional<double>      yield_rate)
{
    if (yield_rate && (*yield_rate < 0.0 || *yield_rate > 1.0))
        throw std::invalid_argument("yield_rate must be between 0.0 and 1.0.");

    json data = load();
    for (auto& j_item : data["inventory"]) {
        if (j_item["sample_id"] == sample_id) {
            if (sample_name)               j_item["sample_name"]                 = *sample_name;
            if (avg_production_time_hours) j_item["avg_production_time_hours"]   = *avg_production_time_hours;
            if (yield_rate)                j_item["yield_rate"]                  = *yield_rate;
            save(data);
            return j_item.get<InventoryItem>();
        }
    }
    throw std::out_of_range("Unknown sample_id: " + sample_id);
}

// Delete
void InventoryManager::remove(const std::string& sample_id) {
    json data = load();
    auto& arr = data["inventory"];
    auto it = std::remove_if(arr.begin(), arr.end(),
        [&](const json& j) { return j["sample_id"] == sample_id; });
    if (it == arr.end())
        throw std::out_of_range("Unknown sample_id: " + sample_id);
    arr.erase(it, arr.end());
    save(data);
}


// ═══════════════════════════════════════════════════════════════════
// OrderManager
// ═══════════════════════════════════════════════════════════════════

OrderManager::OrderManager(fs::path file_path)
    : file_path_(std::move(file_path)) {}

json OrderManager::load() const {
    json data = load_file(file_path_);
    if (!data.contains("orders")) data["orders"] = json::array();
    return data;
}
void OrderManager::save(const json& data) const { save_file(file_path_, data); }

std::string OrderManager::new_order_number(const json& orders_arr) const {
    std::string prefix = "ORD-" + today_str() + "-";
    int max_seq = 0;
    for (const auto& o : orders_arr) {
        std::string num = o["order_number"].get<std::string>();
        if (num.rfind(prefix, 0) == 0) {
            try { max_seq = std::max(max_seq, std::stoi(num.substr(prefix.size()))); }
            catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << prefix << std::setw(4) << std::setfill('0') << (max_seq + 1);
    return oss.str();
}

// Create
Order OrderManager::add(
    const std::string& sample_id,
    const std::string& sample_name,
    int                order_quantity,
    const std::string& customer_id,
    const std::string& company_name,
    const std::string& contact_person,
    const std::string& contact_email,
    const std::string& contact_phone)
{
    json data = load();
    Order o;
    o.order_number   = new_order_number(data["orders"]);
    o.sample_id      = sample_id;
    o.sample_name    = sample_name;
    o.order_quantity = order_quantity;
    o.customer       = {customer_id, company_name, contact_person, contact_email, contact_phone};
    o.order_date     = now_iso();
    o.status         = OrderStatus::PENDING;

    data["orders"].push_back(o);
    save(data);
    return o;
}

// Read
std::vector<Order> OrderManager::get_all() const {
    return load()["orders"].get<std::vector<Order>>();
}
std::optional<Order> OrderManager::get_by_order_number(const std::string& order_number) const {
    for (const auto& o : get_all())
        if (o.order_number == order_number) return o;
    return std::nullopt;
}
std::vector<Order> OrderManager::get_by_sample_id(const std::string& sample_id) const {
    std::vector<Order> result;
    for (const auto& o : get_all())
        if (o.sample_id == sample_id) result.push_back(o);
    return result;
}
std::vector<Order> OrderManager::get_by_status(const std::string& status) const {
    std::vector<Order> result;
    for (const auto& o : get_all())
        if (o.status == status) result.push_back(o);
    return result;
}

// Update
Order OrderManager::update_status(const std::string& order_number, const std::string& status) {
    static const std::vector<std::string> valid = {
        OrderStatus::PENDING, OrderStatus::IN_PROGRESS,
        OrderStatus::SHIPPED, OrderStatus::CANCELLED
    };
    if (std::find(valid.begin(), valid.end(), status) == valid.end())
        throw std::invalid_argument("Invalid order status: " + status);

    json data = load();
    for (auto& j_order : data["orders"]) {
        if (j_order["order_number"] == order_number) {
            j_order["status"] = status;
            save(data);
            return j_order.get<Order>();
        }
    }
    throw std::out_of_range("Unknown order number: " + order_number);
}

// Delete
void OrderManager::remove(const std::string& order_number) {
    json data = load();
    auto& arr = data["orders"];
    auto it = std::remove_if(arr.begin(), arr.end(),
        [&](const json& j) { return j["order_number"] == order_number; });
    if (it == arr.end())
        throw std::out_of_range("Unknown order number: " + order_number);
    arr.erase(it, arr.end());
    save(data);
}


// ═══════════════════════════════════════════════════════════════════
// ProductionManager
// ═══════════════════════════════════════════════════════════════════

ProductionManager::ProductionManager(fs::path file_path)
    : file_path_(std::move(file_path)) {}

json ProductionManager::load() const {
    json data = load_file(file_path_);
    if (!data.contains("production")) data["production"] = json::array();
    return data;
}
void ProductionManager::save(const json& data) const { save_file(file_path_, data); }

std::string ProductionManager::new_production_id(const json& prod_arr) const {
    std::string prefix = "PROD-" + today_str() + "-";
    int max_seq = 0;
    for (const auto& p : prod_arr) {
        std::string id = p["production_id"].get<std::string>();
        if (id.rfind(prefix, 0) == 0) {
            try { max_seq = std::max(max_seq, std::stoi(id.substr(prefix.size()))); }
            catch (...) {}
        }
    }
    std::ostringstream oss;
    oss << prefix << std::setw(4) << std::setfill('0') << (max_seq + 1);
    return oss.str();
}

// Create
ProductionItem ProductionManager::enqueue(
    const std::string& sample_id,
    const std::string& sample_name,
    const std::string& order_number,
    int planned_quantity)
{
    json data = load();
    ProductionItem p;
    p.production_id    = new_production_id(data["production"]);
    p.sample_id        = sample_id;
    p.sample_name      = sample_name;
    p.order_number     = order_number;
    p.planned_quantity = planned_quantity;
    p.status           = ProductionStatus::WAITING;
    p.queued_at        = now_iso();
    p.progress_pct     = 0;

    data["production"].push_back(p);
    save(data);
    return p;
}

// Read
std::vector<ProductionItem> ProductionManager::get_all() const {
    return load()["production"].get<std::vector<ProductionItem>>();
}
std::optional<ProductionItem> ProductionManager::get_by_id(const std::string& production_id) const {
    for (const auto& p : get_all())
        if (p.production_id == production_id) return p;
    return std::nullopt;
}
std::vector<ProductionItem> ProductionManager::get_by_status(const std::string& status) const {
    std::vector<ProductionItem> result;
    for (const auto& p : get_all())
        if (p.status == status) result.push_back(p);
    return result;
}
std::vector<ProductionItem> ProductionManager::get_by_sample_id(const std::string& sample_id) const {
    std::vector<ProductionItem> result;
    for (const auto& p : get_all())
        if (p.sample_id == sample_id) result.push_back(p);
    return result;
}

// Update
ProductionItem ProductionManager::start(
    const std::string& production_id,
    const std::string& estimated_completion)
{
    json data = load();
    for (auto& j_item : data["production"]) {
        if (j_item["production_id"] == production_id) {
            if (j_item["status"] != ProductionStatus::WAITING)
                throw std::runtime_error(
                    "Not in waiting status. Current: " + j_item["status"].get<std::string>());
            j_item["status"]               = ProductionStatus::IN_PRODUCTION;
            j_item["started_at"]           = now_iso();
            j_item["estimated_completion"] = estimated_completion;
            save(data);
            return j_item.get<ProductionItem>();
        }
    }
    throw std::out_of_range("Unknown production_id: " + production_id);
}

ProductionItem ProductionManager::update_progress(
    const std::string& production_id, int progress_pct)
{
    if (progress_pct < 0 || progress_pct > 100)
        throw std::invalid_argument("progress_pct must be between 0 and 100.");

    json data = load();
    for (auto& j_item : data["production"]) {
        if (j_item["production_id"] == production_id) {
            j_item["progress_pct"] = progress_pct;
            save(data);
            return j_item.get<ProductionItem>();
        }
    }
    throw std::out_of_range("Unknown production_id: " + production_id);
}

ProductionItem ProductionManager::complete(const std::string& production_id) {
    json data = load();
    auto& arr = data["production"];
    for (auto it = arr.begin(); it != arr.end(); ++it) {
        if ((*it)["production_id"] == production_id) {
            if ((*it)["status"] != ProductionStatus::IN_PRODUCTION)
                throw std::runtime_error(
                    "Not in production status. Current: " + (*it)["status"].get<std::string>());
            (*it)["progress_pct"] = 100;
            ProductionItem completed = it->get<ProductionItem>();
            arr.erase(it);
            save(data);
            return completed;
        }
    }
    throw std::out_of_range("Unknown production_id: " + production_id);
}

// Delete
void ProductionManager::cancel(const std::string& production_id) {
    json data = load();
    auto& arr = data["production"];
    for (auto it = arr.begin(); it != arr.end(); ++it) {
        if ((*it)["production_id"] == production_id) {
            if ((*it)["status"] != ProductionStatus::WAITING)
                throw std::runtime_error(
                    "Only waiting items can be cancelled. Current: "
                    + (*it)["status"].get<std::string>());
            arr.erase(it);
            save(data);
            return;
        }
    }
    throw std::out_of_range("Unknown production_id: " + production_id);
}
