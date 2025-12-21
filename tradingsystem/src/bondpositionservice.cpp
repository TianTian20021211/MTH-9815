/**
 * bondpositionservice.cpp
 * Bond Position Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondpositionservice.hpp"
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondPositionService implementation
Position<Bond>& BondPositionService::GetData(string key) {
  static Position<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)));
  auto it = productMap.find(key);
  if (it != productMap.end()) {
    static Position<Bond> pos(it->second);
    return pos;
  }
  return dummy;
}

void BondPositionService::OnMessage(Position<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  productMap[productId] = data.GetProduct();
  
  // Notify all listeners
  for (auto listener : listeners) {
    listener->ProcessAdd(data);
  }
}

void BondPositionService::AddListener(ServiceListener<Position<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<Position<Bond>>*>& BondPositionService::GetListeners() const {
  return listeners;
}

void BondPositionService::AddTrade(const Trade<Bond> &trade) {
  string productId = trade.GetProduct().GetProductId();
  string book = trade.GetBook();
  long quantity = trade.GetQuantity();
  Side side = trade.GetSide();
  
  // Store product
  auto prodIt = productMap.find(productId);
  if (prodIt == productMap.end()) {
    productMap.insert(make_pair(productId, trade.GetProduct()));
  } else {
    prodIt->second = trade.GetProduct();
  }
  
  // Initialize if needed
  auto posIt = positionData.find(productId);
  if (posIt == positionData.end()) {
    positionData.insert(make_pair(productId, map<string, long>()));
  }
  
  // Update position
  auto& bookMap = positionData[productId];
  auto bookIt = bookMap.find(book);
  long currentPos = (bookIt != bookMap.end()) ? bookIt->second : 0;
  long newPos = currentPos + (side == BUY ? quantity : -quantity);
  bookMap[book] = newPos;
  
  // Create Position object for notification
  // Note: Position template's private map can't be set, so listeners
  // will receive Position objects with empty maps
  Position<Bond> position(trade.GetProduct());
  
  // Notify listeners
  for (auto listener : listeners) {
    if (listener != nullptr) {
      listener->ProcessUpdate(position);
    }
  }
}

long BondPositionService::GetPosition(const string& productId, const string& book) {
  if (positionData.find(productId) != positionData.end()) {
    if (positionData[productId].find(book) != positionData[productId].end()) {
      return positionData[productId][book];
    }
  }
  return 0;
}

long BondPositionService::GetAggregatePosition(const string& productId) {
  if (positionData.find(productId) != positionData.end()) {
    long total = 0;
    for (const auto& pair : positionData[productId]) {
      total += pair.second;
    }
    return total;
  }
  return 0;
}

// BondPositionServiceListener implementation
BondPositionServiceListener::BondPositionServiceListener(BondPositionService* _positionService)
  : positionService(_positionService) {}

void BondPositionServiceListener::ProcessAdd(Trade<Bond> &data) {
  positionService->AddTrade(data);
}

void BondPositionServiceListener::ProcessRemove(Trade<Bond> &data) {}

void BondPositionServiceListener::ProcessUpdate(Trade<Bond> &data) {
  positionService->AddTrade(data);
}

