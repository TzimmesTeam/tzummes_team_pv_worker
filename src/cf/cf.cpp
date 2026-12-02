#include "cf.h"

CashFlowItem::CashFlowItem(std::string deal_id, std::string payment_date,
                           std::string payment_type, double amount,
                           double remaining_balance, int days_from_period_start)
    : deal_id(deal_id), payment_date(payment_date), payment_type(payment_type),
      amount(amount), remaining_balance(remaining_balance),
      days_from_period_start(days_from_period_start) {}

const std::string &CashFlowItem::get_deal_id() const { return deal_id; }
const std::string &CashFlowItem::get_payment_date() const {
  return payment_date;
}
const std::string &CashFlowItem::get_payment_type() const {
  return payment_type;
}
double CashFlowItem::get_amount() const { return amount; }
double CashFlowItem::get_remaining_balance() const { return remaining_balance; }
int CashFlowItem::get_days_from_period_start() const {
  return days_from_period_start;
}

Cf::Cf(std::string id) : deal_id(id) {}

void Cf::add_cash_flow(const CashFlowItem &cf) { cash_flows.push_back(cf); }

const std::vector<CashFlowItem> &Cf::get_cash_flows() const {
  return cash_flows;
}

std::string Cf::get_deal_id() const { return deal_id; }