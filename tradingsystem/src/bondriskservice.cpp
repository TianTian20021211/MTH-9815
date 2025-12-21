/**
 * bondriskservice.cpp
 * Bond Risk Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondriskservice.hpp"
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondRiskService implementation
const map<string, PV01<BucketedSector<Bond>>>& BondRiskService::GetBucketedRisks() const {
  return bucketedRisks;
}

PV01<Bond>& BondRiskService::GetData(string key) {
  static PV01<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), 0.0, 0);
  auto it = risks.find(key);
  if (it != risks.end()) {
    return it->second;
  }
  return dummy;
}

void BondRiskService::OnMessage(PV01<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  auto it = risks.find(productId);
  if (it != risks.end()) {
    it->second = data;
  } else {
    risks.insert(make_pair(productId, data));
  }
  
  // Notify all listeners
  for (auto listener : listeners) {
    listener->ProcessAdd(data);
  }
}

void BondRiskService::AddListener(ServiceListener<PV01<Bond>> *listener) {
  listeners.push_back(listener);
}

const vector<ServiceListener<PV01<Bond>>*>& BondRiskService::GetListeners() const {
  return listeners;
}

void BondRiskService::AddPosition(Position<Bond> &position) {
  string productId = position.GetProduct().GetProductId();
  
  // Note: Position.GetAggregatePosition() returns 0 in base implementation
  // We'll need to get quantity from the position service directly
  // For now, we'll use a default quantity
  long aggregateQty = 0;  // This should come from position service
  
  // Get PV01 for this security
  string tenor = GetTenorFromProductId(productId);
  double pv01 = BondService::GetPV01(tenor);
  
  // Create PV01 object
  PV01<Bond> pv01Obj(position.GetProduct(), pv01, aggregateQty);
  auto it = risks.find(productId);
  if (it != risks.end()) {
    it->second = pv01Obj;
  } else {
    risks.insert(make_pair(productId, pv01Obj));
  }
  
  // Update bucketed risks
  UpdateBucketedRisks(position);
  
  // Notify listeners
  for (auto listener : listeners) {
    listener->ProcessAdd(pv01Obj);
  }
}

void BondRiskService::AddPositionWithQuantity(const Bond& product, long quantity) {
  string productId = product.GetProductId();
  string tenor = GetTenorFromProductId(productId);
  double pv01 = BondService::GetPV01(tenor);
  
  PV01<Bond> pv01Obj(product, pv01, quantity);
  auto it = risks.find(productId);
  if (it != risks.end()) {
    it->second = pv01Obj;
  } else {
    risks.insert(make_pair(productId, pv01Obj));
  }
  
  // Update bucketed risks when position changes
  Position<Bond> position(product);
  UpdateBucketedRisks(position);
  
  // Notify listeners
  for (auto listener : listeners) {
    listener->ProcessAdd(pv01Obj);
  }
}

void BondRiskService::SetPositionService(BondPositionService* _positionService) {
  positionService = _positionService;
}

const PV01<BucketedSector<Bond>>& BondRiskService::GetBucketedRisk(const BucketedSector<Bond> &sector) const {
  static PV01<BucketedSector<Bond>> dummy(BucketedSector<Bond>(vector<Bond>(), "DUMMY"), 0.0, 0);
  string sectorName = sector.GetName();
  if (bucketedRisks.find(sectorName) != bucketedRisks.end()) {
    return bucketedRisks.at(sectorName);
  }
  return dummy;
}

string BondRiskService::GetTenorFromProductId(const string& productId) {
  // Map CUSIPs to tenors based on bond data
  if (productId == "912828XJ8") return "2Y";
  if (productId == "912828XK5") return "3Y";
  if (productId == "912828XL3") return "5Y";
  if (productId == "912828XM1") return "7Y";
  if (productId == "912828XN9") return "10Y";
  if (productId == "912828XP4") return "20Y";
  if (productId == "912828XQ2") return "30Y";
  return "10Y";
}

void BondRiskService::UpdateBucketedRisks(const Position<Bond>& position) {
  // Update FrontEnd (2Y, 3Y), Belly (5Y, 7Y, 10Y), LongEnd (20Y, 30Y) buckets
  string productId = position.GetProduct().GetProductId();
  string tenor = GetTenorFromProductId(productId);
  
  // Determine which bucket this security belongs to
  string bucketName;
  vector<Bond> bucketBonds;
  
  if (tenor == "2Y" || tenor == "3Y") {
    bucketName = "FrontEnd";
    // Add bonds for FrontEnd bucket
    if (tenor == "2Y") bucketBonds.push_back(position.GetProduct());
    if (tenor == "3Y") bucketBonds.push_back(position.GetProduct());
  } else if (tenor == "5Y" || tenor == "7Y" || tenor == "10Y") {
    bucketName = "Belly";
    bucketBonds.push_back(position.GetProduct());
  } else if (tenor == "20Y" || tenor == "30Y") {
    bucketName = "LongEnd";
    bucketBonds.push_back(position.GetProduct());
  }
  
  if (!bucketName.empty()) {
    // Get or create bucketed sector
    BucketedSector<Bond> sector(bucketBonds, bucketName);
    
    // Aggregate PV01 for the bucket - sum all securities in the bucket
    double bucketPV01 = 0.0;
    long bucketQty = 0;
    
    // Sum all securities in this bucket
    if (bucketName == "FrontEnd") {
      // Sum 2Y and 3Y
      if (positionService) {
        long qty2Y = positionService->GetAggregatePosition("912828XJ8");
        long qty3Y = positionService->GetAggregatePosition("912828XK5");
        bucketQty = qty2Y + qty3Y;
        bucketPV01 = BondService::GetPV01("2Y") * (qty2Y / 1000000.0) + 
                     BondService::GetPV01("3Y") * (qty3Y / 1000000.0);
      }
    } else if (bucketName == "Belly") {
      // Sum 5Y, 7Y, 10Y
      if (positionService) {
        long qty5Y = positionService->GetAggregatePosition("912828XL3");
        long qty7Y = positionService->GetAggregatePosition("912828XM1");
        long qty10Y = positionService->GetAggregatePosition("912828XN9");
        bucketQty = qty5Y + qty7Y + qty10Y;
        bucketPV01 = BondService::GetPV01("5Y") * (qty5Y / 1000000.0) + 
                     BondService::GetPV01("7Y") * (qty7Y / 1000000.0) + 
                     BondService::GetPV01("10Y") * (qty10Y / 1000000.0);
      }
    } else if (bucketName == "LongEnd") {
      // Sum 20Y and 30Y
      if (positionService) {
        long qty20Y = positionService->GetAggregatePosition("912828XP4");
        long qty30Y = positionService->GetAggregatePosition("912828XQ2");
        bucketQty = qty20Y + qty30Y;
        bucketPV01 = BondService::GetPV01("20Y") * (qty20Y / 1000000.0) + 
                     BondService::GetPV01("30Y") * (qty30Y / 1000000.0);
      }
    }
    
    PV01<BucketedSector<Bond>> bucketedPV01(sector, bucketPV01, bucketQty);
    
    auto it = bucketedRisks.find(bucketName);
    if (it != bucketedRisks.end()) {
      it->second = bucketedPV01;
    } else {
      bucketedRisks.insert(make_pair(bucketName, bucketedPV01));
    }
  }
}

// BondRiskServiceListener implementation
BondRiskServiceListener::BondRiskServiceListener(BondRiskService* _riskService, BondPositionService* _positionService)
  : riskService(_riskService), positionService(_positionService) {}

void BondRiskServiceListener::ProcessAdd(Position<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  long aggregateQty = positionService->GetAggregatePosition(productId);
  riskService->AddPositionWithQuantity(data.GetProduct(), aggregateQty);
}

void BondRiskServiceListener::ProcessRemove(Position<Bond> &data) {}

void BondRiskServiceListener::ProcessUpdate(Position<Bond> &data) {
  string productId = data.GetProduct().GetProductId();
  long aggregateQty = positionService->GetAggregatePosition(productId);
  riskService->AddPositionWithQuantity(data.GetProduct(), aggregateQty);
}

