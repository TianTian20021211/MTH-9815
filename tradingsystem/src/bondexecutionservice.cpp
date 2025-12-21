/**
 * bondexecutionservice.cpp
 * Bond Execution Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondexecutionservice.hpp"
#include "bondtradebookingservice.hpp"
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondExecutionService implementation
BondExecutionService::BondExecutionService(BondTradeBookingService* _tradeBookingService)
  : connector(nullptr), tradeBookingService(_tradeBookingService), bookCounter(0) {}

ExecutionOrder<Bond>& BondExecutionService::GetData(string key) {
  static ExecutionOrder<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), BID, "", MARKET, 0.0, 0, 0, "", false);
  auto it = orders.find(key);
  if (it != orders.end()) {
    return it->second;
  }
  return dummy;
}

void BondExecutionService::OnMessage(ExecutionOrder<Bond> &data) {
  string orderId = data.GetOrderId();
  auto it = orders.find(orderId);
  if (it != orders.end()) {
    it->second = data;
  } else {
    orders.insert(make_pair(orderId, data));
  }
  
  // Execute the order
  ExecuteOrder(data, CME);
}

void BondExecutionService::AddListener(ServiceListener<ExecutionOrder<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<ExecutionOrder<Bond>>*>& BondExecutionService::GetListeners() const {
  return listeners;
}

void BondExecutionService::SetOrderSide(const string& orderId, PricingSide side) {
  orderSides[orderId] = side;
}

void BondExecutionService::ExecuteOrder(const ExecutionOrder<Bond>& order, Market market) {
  // Create a trade from the execution
  string tradeId = "TRADE" + to_string(bookCounter);
  
  // Cycle through books: TRSY1, TRSY2, TRSY3
  vector<string> books = {"TRSY1", "TRSY2", "TRSY3"};
  string book = books[bookCounter % 3];
  bookCounter++;
  
  // Convert PricingSide to Side
  // Get side from our tracking map
  PricingSide pricingSide = BID;  // Default
  if (orderSides.find(order.GetOrderId()) != orderSides.end()) {
    pricingSide = orderSides[order.GetOrderId()];
  }
  // BID side means we're selling (taking the bid), OFFER means we're buying (taking the offer)
  Side side = (pricingSide == BID) ? SELL : BUY;
  
  // Create trade
  Trade<Bond> trade(
    order.GetProduct(),
    tradeId,
    order.GetPrice(),
    book,
    order.GetVisibleQuantity() + order.GetHiddenQuantity(),
    side
  );
  
  // Send to TradeBookingService via listener
  for (auto listener : listeners) {
    ExecutionOrder<Bond> nonConstOrder = order;
    listener->ProcessAdd(nonConstOrder);
  }
  
  // Also send trade to TradeBookingService
  if (tradeBookingService) {
    tradeBookingService->OnMessage(trade);
  }
  
  // Publish execution via connector
  if (connector) {
    ExecutionOrder<Bond> nonConstOrder = order;
    connector->Publish(nonConstOrder);
  }
}

void BondExecutionService::SetConnector(Connector<ExecutionOrder<Bond>>* _connector) {
  connector = _connector;
}

Connector<ExecutionOrder<Bond>>* BondExecutionService::GetConnector() {
  return connector;
}

// BondExecutionServiceListener implementation
BondExecutionServiceListener::BondExecutionServiceListener(BondExecutionService* _executionService)
  : executionService(_executionService) {}

void BondExecutionServiceListener::ProcessAdd(ExecutionOrder<Bond> &data) {
  executionService->OnMessage(data);
}

void BondExecutionServiceListener::ProcessRemove(ExecutionOrder<Bond> &data) {}

void BondExecutionServiceListener::ProcessUpdate(ExecutionOrder<Bond> &data) {
  executionService->OnMessage(data);
}

