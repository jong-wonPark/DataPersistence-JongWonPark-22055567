#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include "DataPersistence.h"

namespace fs = std::filesystem;

// Reset demo data on every run to prevent duplicate ID exceptions
static void reset_data(const fs::path& dir) {
    const std::pair<fs::path, const char*> files[] = {
        {dir / "inventory.json",  R"({"inventory":[]})"},
        {dir / "orders.json",     R"({"orders":[]})"},
        {dir / "production.json", R"({"production":[]})"},
    };
    fs::create_directories(dir);
    for (auto& [path, content] : files) {
        std::ofstream f(path, std::ios::out | std::ios::trunc);
        f << content;
    }
}

// ─── 출력 헬퍼 ────────────────────────────────────────────────────

static void sep(const std::string& title) {
    std::cout << "\n=== " << title << " ===\n";
}

static void print(const InventoryItem& item) {
    std::cout << "  [" << item.sample_id << "] " << item.sample_name
              << "  |  avg time: " << item.avg_production_time_hours << "h"
              << "  |  yield: " << std::fixed << std::setprecision(0)
              << (item.yield_rate * 100) << "%"
              << "  |  stock: " << item.current_stock.quantity
              << item.current_stock.unit << "\n";
}

static void print(const Order& o) {
    std::cout << "  [" << o.order_number << "] " << o.sample_name
              << "  |  qty: " << o.order_quantity
              << "  |  customer: " << o.customer.company_name
              << "  |  status: " << o.status << "\n";
}

static void print(const ProductionItem& p) {
    std::cout << "  [" << p.production_id << "] " << p.sample_name
              << "  |  order: " << p.order_number
              << "  |  planned qty: " << p.planned_quantity
              << "  |  status: " << p.status
              << "  |  progress: " << p.progress_pct << "%\n";
}

template <typename T>
static void print_all(const std::vector<T>& items, const std::string& label) {
    std::cout << "  -- " << label << " (" << items.size() << ") --\n";
    for (const auto& item : items) print(item);
    if (items.empty()) std::cout << "  (none)\n";
}

// ─── main ─────────────────────────────────────────────────────────

int main() {
    fs::path data_dir = fs::path("data");

    reset_data(data_dir);

    InventoryManager  inv (data_dir / "inventory.json");
    OrderManager      ord (data_dir / "orders.json");
    ProductionManager prod(data_dir / "production.json");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 재고(Inventory) CRUD
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    sep("Inventory CRUD");

    // [CREATE]
    std::cout << "[CREATE] Add 3 sample items\n";
    auto i1 = inv.add("S001", "Silicon Wafer 200mm",  48.0, 0.95, 120);
    auto i2 = inv.add("S002", "GaAs Wafer 150mm",     72.0, 0.88,  45);
    auto i3 = inv.add("S003", "SiC Epitaxial 100mm",  96.0, 0.82,  30);
    print(i1); print(i2); print(i3);

    // [READ]
    std::cout << "\n[READ] All inventory\n";
    print_all(inv.get_all(), "all");

    std::cout << "\n[READ] Single item by ID (S002)\n";
    if (auto found = inv.get_by_id("S002"))
        print(*found);

    // [UPDATE] stock quantity
    std::cout << "\n[UPDATE] S001 +50 in, S003 -10 out\n";
    print(inv.update_stock("S001", +50));
    print(inv.update_stock("S003", -10));

    // [UPDATE] item info
    std::cout << "\n[UPDATE] S002 yield -> 0.90\n";
    print(inv.update_info("S002", std::nullopt, std::nullopt, 0.90));

    // [DELETE]
    std::cout << "\n[DELETE] Remove S003\n";
    inv.remove("S003");
    print_all(inv.get_all(), "after delete");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 주문(Order) CRUD
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    sep("Order CRUD");

    // [CREATE]
    std::cout << "[CREATE] Add 2 orders\n";
    auto o1 = ord.add("S001", "Silicon Wafer 200mm", 50,
                      "C001", "Samsung Electronics", "CS Kim", "cskim@sec.com",  "02-1234-5678");
    auto o2 = ord.add("S002", "GaAs Wafer 150mm",    20,
                      "C002", "SK Hynix",            "YH Lee", "yhlee@sk.com",   "02-9876-5432");
    print(o1); print(o2);

    // [READ]
    std::cout << "\n[READ] All orders\n";
    print_all(ord.get_all(), "all");

    std::cout << "\n[READ] By status (pending)\n";
    print_all(ord.get_by_status(OrderStatus::PENDING), "pending");

    std::cout << "\n[READ] By sample (S001)\n";
    print_all(ord.get_by_sample_id("S001"), "S001 orders");

    // [UPDATE] order status
    std::cout << "\n[UPDATE] " << o1.order_number << " -> in_progress\n";
    print(ord.update_status(o1.order_number, OrderStatus::IN_PROGRESS));

    // [DELETE]
    std::cout << "\n[DELETE] Remove " << o2.order_number << "\n";
    ord.remove(o2.order_number);
    print_all(ord.get_all(), "after delete");

    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    // 생산(Production) CRUD
    // ━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━
    sep("Production CRUD");

    // [CREATE] enqueue production items
    std::cout << "[CREATE] Enqueue 2 production items\n";
    auto p1 = prod.enqueue("S001", "Silicon Wafer 200mm", o1.order_number, 50);
    auto p2 = prod.enqueue("S002", "GaAs Wafer 150mm",    o1.order_number, 20);
    print(p1); print(p2);

    // [READ]
    std::cout << "\n[READ] All production\n";
    print_all(prod.get_all(), "all");

    std::cout << "\n[READ] By status (waiting)\n";
    print_all(prod.get_by_status(ProductionStatus::WAITING), "waiting");

    // [UPDATE] start production
    std::cout << "\n[UPDATE] " << p1.production_id << " start production\n";
    print(prod.start(p1.production_id, "2026-05-10T09:00:00"));

    // [UPDATE] update progress
    std::cout << "\n[UPDATE] " << p1.production_id << " progress 45%\n";
    print(prod.update_progress(p1.production_id, 45));

    // [DELETE] cancel waiting item
    std::cout << "\n[DELETE] Cancel " << p2.production_id << "\n";
    prod.cancel(p2.production_id);
    print_all(prod.get_all(), "after cancel");

    // [UPDATE] complete production (removes from queue)
    std::cout << "\n[UPDATE] " << p1.production_id << " complete\n";
    auto completed = prod.complete(p1.production_id);
    std::cout << "  completed: " << completed.production_id
              << "  qty: " << completed.planned_quantity << "EA\n";

    std::cout << "\n[READ] Final production state\n";
    print_all(prod.get_all(), "final");

    std::cout << "\nAll data saved to JSON files in data/ directory.\n";
    return 0;
}
