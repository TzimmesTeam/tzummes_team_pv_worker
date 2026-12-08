#pragma once
#include <string>
#include <vector>

struct CashFlowItem {
  std::string deal_id;
  std::string payment_date;
  std::string payment_type;
  double amount;
  double remaining_balance;
  long long days_from_period_start;

  CashFlowItem(std::string deal_id, std::string payment_date,
               std::string payment_type, double amount,
               double remaining_balance, long long days_from_period_start)
      : deal_id(std::move(deal_id)), payment_date(std::move(payment_date)),
        payment_type(std::move(payment_type)), amount(amount),
        remaining_balance(remaining_balance),
        days_from_period_start(days_from_period_start) {}

  const std::string &get_deal_id() const { return deal_id; }
  const std::string &get_payment_date() const { return payment_date; }
  const std::string &get_payment_type() const { return payment_type; }
  double get_amount() const { return amount; }
  double get_remaining_balance() const { return remaining_balance; }
  long long get_days_from_period_start() const {
    return days_from_period_start;
  }
};

class Cf final {
public:
  explicit Cf(std::string deal_id) : deal_id(std::move(deal_id)) {}

  void add_cash_flow(const CashFlowItem &item) {
    cash_flows.push_back(item);
  }

  const std::string &get_deal_id() const { return deal_id; }
  const std::vector<CashFlowItem> &get_cash_flows() const {
    return cash_flows;
  }

private:
  std::string deal_id;
  std::vector<CashFlowItem> cash_flows;
};