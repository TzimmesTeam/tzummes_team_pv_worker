#pragma once
#include <iomanip>
#include <string>
#include <vector>

class CashFlowItem final {
public:
  CashFlowItem(std::string deal_id, std::string payment_date,
               std::string payment_type, double amount,
               double remaining_balance, int days_from_period_start);

  const std::string &get_deal_id() const;
  const std::string &get_payment_date() const;
  const std::string &get_payment_type() const;
  double get_amount() const;
  double get_remaining_balance() const;
  int get_days_from_period_start() const;

private:
  std::string deal_id;
  std::string payment_date;
  std::string payment_type;
  double amount;
  double remaining_balance;
  int days_from_period_start;
};

class Cf final {
public:
  Cf(std::string id);
  void add_cash_flow(const CashFlowItem &cf);
  const std::vector<CashFlowItem> &get_cash_flows() const;
  std::string get_deal_id() const;

private:
  std::string deal_id;
  std::vector<CashFlowItem> cash_flows;
};
