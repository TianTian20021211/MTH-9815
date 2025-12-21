/**
 * bondhistoricaldataservice.cpp
 * Bond Historical Data Service implementations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#include "bondhistoricaldataservice.hpp"
#include <sstream>
#include <iomanip>
#include <iostream>
#include "boost/date_time/gregorian/gregorian.hpp"

using namespace std;
using namespace boost::gregorian;

// BondHistoricalPositionConnector implementation
BondHistoricalPositionConnector::BondHistoricalPositionConnector(const string& _filename, BondPositionService* _positionService)
  : filename(_filename), positionService(_positionService) {
  file.open(filename, ios::app);
}

void BondHistoricalPositionConnector::Publish(Position<Bond> &data) {
  try {
    if (file.is_open() && positionService) {
      string productId = data.GetProduct().GetProductId();
      
      // Persist per-book positions
      vector<string> books = {"TRSY1", "TRSY2", "TRSY3"};
      for (const string& book : books) {
        long pos = positionService->GetPosition(productId, book);
        if (pos != 0) {
          file << GetTimestamp() << ","
               << productId << ","
               << book << ","
               << pos << endl;
        }
      }
      
      // Persist aggregate position
      long aggregatePos = positionService->GetAggregatePosition(productId);
      file << GetTimestamp() << ","
           << productId << ","
           << "AGGREGATE" << ","
           << aggregatePos << endl;
      
      file.flush();
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalPositionConnector::Publish: " << e.what() << endl;
  }
}

BondHistoricalPositionConnector::~BondHistoricalPositionConnector() {
  if (file.is_open()) file.close();
}

// BondHistoricalPositionService implementation
BondHistoricalPositionService::BondHistoricalPositionService(const string& filename, BondPositionService* positionService) {
  connector = new BondHistoricalPositionConnector(filename, positionService);
}

Position<Bond>& BondHistoricalPositionService::GetData(string key) {
  static Position<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)));
  return dummy;
}

void BondHistoricalPositionService::OnMessage(Position<Bond> &data) {
  PersistData(data.GetProduct().GetProductId(), data);
}

void BondHistoricalPositionService::AddListener(ServiceListener<Position<Bond>> *listener) {}

const vector<ServiceListener<Position<Bond>>*>& BondHistoricalPositionService::GetListeners() const {
  static vector<ServiceListener<Position<Bond>>*> empty;
  return empty;
}

void BondHistoricalPositionService::PersistData(string persistKey, const Position<Bond>& data) {
  if (connector) {
    Position<Bond> nonConstData = data;
    connector->Publish(nonConstData);
  }
}

// BondHistoricalRiskConnector implementation
BondHistoricalRiskConnector::BondHistoricalRiskConnector(const string& _filename, BondRiskService* _riskService)
  : filename(_filename), riskService(_riskService) {
  file.open(filename, ios::app);
}

void BondHistoricalRiskConnector::Publish(PV01<Bond> &data) {
  try {
    if (file.is_open() && riskService) {
      string productId = data.GetProduct().GetProductId();
      double pv01 = data.GetPV01();
      long quantity = data.GetQuantity();
      
      // Persist individual security risk
      file << GetTimestamp() << ","
           << productId << ","
           << pv01 << ","
           << quantity << endl;
      
      // Persist bucketed risks (FrontEnd, Belly, LongEnd)
      const map<string, PV01<BucketedSector<Bond>>>& bucketedRisks = riskService->GetBucketedRisks();
      for (const auto& pair : bucketedRisks) {
        const string& bucketName = pair.first;
        const PV01<BucketedSector<Bond>>& bucketPV01 = pair.second;
        
        file << GetTimestamp() << ","
             << "BUCKET_" << bucketName << ","
             << bucketPV01.GetPV01() << ","
             << bucketPV01.GetQuantity() << endl;
      }
      
      file.flush();
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalRiskConnector::Publish: " << e.what() << endl;
  }
}

BondHistoricalRiskConnector::~BondHistoricalRiskConnector() {
  if (file.is_open()) file.close();
}

// BondHistoricalRiskService implementation
BondHistoricalRiskService::BondHistoricalRiskService(const string& filename, const map<string, Bond>& _bonds, BondRiskService* riskService)
  : bonds(_bonds) {
  connector = new BondHistoricalRiskConnector(filename, riskService);
}

PV01<Bond>& BondHistoricalRiskService::GetData(string key) {
  static PV01<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), 0.0, 0);
  return dummy;
}

void BondHistoricalRiskService::OnMessage(PV01<Bond> &data) {
  PersistData(data.GetProduct().GetProductId(), data);
}

void BondHistoricalRiskService::AddListener(ServiceListener<PV01<Bond>> *listener) {}

const vector<ServiceListener<PV01<Bond>>*>& BondHistoricalRiskService::GetListeners() const {
  static vector<ServiceListener<PV01<Bond>>*> empty;
  return empty;
}

void BondHistoricalRiskService::PersistData(string persistKey, const PV01<Bond>& data) {
  if (connector) {
    PV01<Bond> nonConstData = data;
    connector->Publish(nonConstData);
  }
}

// BondHistoricalExecutionConnector implementation
BondHistoricalExecutionConnector::BondHistoricalExecutionConnector(const string& _filename) : filename(_filename) {
  file.open(filename, ios::app);
}

void BondHistoricalExecutionConnector::Publish(ExecutionOrder<Bond> &data) {
  try {
    if (file.is_open()) {
      string orderId = data.GetOrderId();
      string productId = data.GetProduct().GetProductId();
      double price = data.GetPrice();
      long quantity = data.GetVisibleQuantity();
      
      // Convert price to fractional notation
      string fractionalPrice = PriceUtils::DecimalToFractional(price);
      
      // Note: ExecutionOrder doesn't expose side directly
      file << GetTimestamp() << ","
           << orderId << ","
           << productId << ","
           << "BID" << ","  // Side not directly accessible
           << fractionalPrice << ","
           << quantity << endl;
      
      file.flush();
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalExecutionConnector::Publish: " << e.what() << endl;
  }
}

BondHistoricalExecutionConnector::~BondHistoricalExecutionConnector() {
  if (file.is_open()) file.close();
}

// BondHistoricalExecutionService implementation
BondHistoricalExecutionService::BondHistoricalExecutionService(const string& filename) {
  connector = new BondHistoricalExecutionConnector(filename);
}

ExecutionOrder<Bond>& BondHistoricalExecutionService::GetData(string key) {
  static ExecutionOrder<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), BID, "", MARKET, 0.0, 0, 0, "", false);
  return dummy;
}

void BondHistoricalExecutionService::OnMessage(ExecutionOrder<Bond> &data) {
  PersistData(data.GetOrderId(), data);
}

void BondHistoricalExecutionService::AddListener(ServiceListener<ExecutionOrder<Bond>> *listener) {}

const vector<ServiceListener<ExecutionOrder<Bond>>*>& BondHistoricalExecutionService::GetListeners() const {
  static vector<ServiceListener<ExecutionOrder<Bond>>*> empty;
  return empty;
}

void BondHistoricalExecutionService::PersistData(string persistKey, const ExecutionOrder<Bond>& data) {
  if (connector) {
    ExecutionOrder<Bond> nonConstData = data;
    connector->Publish(nonConstData);
  }
}

// BondHistoricalStreamingConnector implementation
BondHistoricalStreamingConnector::BondHistoricalStreamingConnector(const string& _filename) : filename(_filename) {
  file.open(filename, ios::app);
}

void BondHistoricalStreamingConnector::Publish(PriceStream<Bond> &data) {
  try {
    if (file.is_open()) {
      string productId = data.GetProduct().GetProductId();
      const PriceStreamOrder& bidOrder = data.GetBidOrder();
      const PriceStreamOrder& offerOrder = data.GetOfferOrder();
      
      // Convert prices to fractional notation
      string bidPrice = PriceUtils::DecimalToFractional(bidOrder.GetPrice());
      string offerPrice = PriceUtils::DecimalToFractional(offerOrder.GetPrice());
      
      file << GetTimestamp() << ","
           << productId << ","
           << bidPrice << ","
           << bidOrder.GetVisibleQuantity() << ","
           << bidOrder.GetHiddenQuantity() << ","
           << offerPrice << ","
           << offerOrder.GetVisibleQuantity() << ","
           << offerOrder.GetHiddenQuantity() << endl;
      
      file.flush();
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalStreamingConnector::Publish: " << e.what() << endl;
  }
}

BondHistoricalStreamingConnector::~BondHistoricalStreamingConnector() {
  if (file.is_open()) file.close();
}

// BondHistoricalStreamingService implementation
BondHistoricalStreamingService::BondHistoricalStreamingService(const string& filename) {
  connector = new BondHistoricalStreamingConnector(filename);
}

PriceStream<Bond>& BondHistoricalStreamingService::GetData(string key) {
  static PriceStream<Bond> dummy(Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)),
                               PriceStreamOrder(0.0, 0, 0, BID),
                               PriceStreamOrder(0.0, 0, 0, OFFER));
  return dummy;
}

void BondHistoricalStreamingService::OnMessage(PriceStream<Bond> &data) {
  PersistData(data.GetProduct().GetProductId(), data);
}

void BondHistoricalStreamingService::AddListener(ServiceListener<PriceStream<Bond>> *listener) {}

const vector<ServiceListener<PriceStream<Bond>>*>& BondHistoricalStreamingService::GetListeners() const {
  static vector<ServiceListener<PriceStream<Bond>>*> empty;
  return empty;
}

void BondHistoricalStreamingService::PersistData(string persistKey, const PriceStream<Bond>& data) {
  try {
    if (connector) {
      PriceStream<Bond> nonConstData = data;
      connector->Publish(nonConstData);
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalStreamingService::PersistData: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in BondHistoricalStreamingService::PersistData" << endl;
  }
}

// BondHistoricalInquiryConnector implementation
BondHistoricalInquiryConnector::BondHistoricalInquiryConnector(const string& _filename) : filename(_filename) {
  file.open(filename, ios::app);
}

void BondHistoricalInquiryConnector::Publish(Inquiry<Bond> &data) {
  try {
    if (file.is_open()) {
      string inquiryId = data.GetInquiryId();
      string productId = data.GetProduct().GetProductId();
      Side side = data.GetSide();
      long quantity = data.GetQuantity();
      double price = data.GetPrice();
      InquiryState state = data.GetState();
      
      // Convert price to fractional notation
      string fractionalPrice = PriceUtils::DecimalToFractional(price);
      
      string stateStr;
      switch (state) {
        case RECEIVED: stateStr = "RECEIVED"; break;
        case QUOTED: stateStr = "QUOTED"; break;
        case DONE: stateStr = "DONE"; break;
        case REJECTED: stateStr = "REJECTED"; break;
        default: stateStr = "UNKNOWN"; break;
      }
      
      file << GetTimestamp() << ","
           << inquiryId << ","
           << productId << ","
           << (side == BUY ? "BUY" : "SELL") << ","
           << quantity << ","
           << fractionalPrice << ","
           << stateStr << endl;
      
      file.flush();
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalInquiryConnector::Publish: " << e.what() << endl;
  }
}

BondHistoricalInquiryConnector::~BondHistoricalInquiryConnector() {
  if (file.is_open()) file.close();
}

// BondHistoricalInquiryService implementation
BondHistoricalInquiryService::BondHistoricalInquiryService(const string& filename) {
  connector = new BondHistoricalInquiryConnector(filename);
}

Inquiry<Bond>& BondHistoricalInquiryService::GetData(string key) {
  static Inquiry<Bond> dummy("", Bond("DUMMY", CUSIP, "T", 0.0, date(2025, 1, 1)), BUY, 0, 0.0, RECEIVED);
  return dummy;
}

void BondHistoricalInquiryService::OnMessage(Inquiry<Bond> &data) {
  PersistData(data.GetInquiryId(), data);
}

void BondHistoricalInquiryService::AddListener(ServiceListener<Inquiry<Bond>> *listener) {}

const vector<ServiceListener<Inquiry<Bond>>*>& BondHistoricalInquiryService::GetListeners() const {
  static vector<ServiceListener<Inquiry<Bond>>*> empty;
  return empty;
}

void BondHistoricalInquiryService::PersistData(string persistKey, const Inquiry<Bond>& data) {
  if (connector) {
    Inquiry<Bond> nonConstData = data;
    connector->Publish(nonConstData);
  }
}

// BondHistoricalPositionListener implementation
BondHistoricalPositionListener::BondHistoricalPositionListener(BondHistoricalPositionService* _historicalService)
  : historicalService(_historicalService) {}

void BondHistoricalPositionListener::ProcessAdd(Position<Bond> &data) {
  historicalService->OnMessage(data);
}

void BondHistoricalPositionListener::ProcessRemove(Position<Bond> &data) {}

void BondHistoricalPositionListener::ProcessUpdate(Position<Bond> &data) {
  historicalService->OnMessage(data);
}

// BondHistoricalRiskListener implementation
BondHistoricalRiskListener::BondHistoricalRiskListener(BondHistoricalRiskService* _historicalService)
  : historicalService(_historicalService) {}

void BondHistoricalRiskListener::ProcessAdd(PV01<Bond> &data) {
  historicalService->OnMessage(data);
}

void BondHistoricalRiskListener::ProcessRemove(PV01<Bond> &data) {}

void BondHistoricalRiskListener::ProcessUpdate(PV01<Bond> &data) {
  historicalService->OnMessage(data);
}

// BondHistoricalExecutionListener implementation
BondHistoricalExecutionListener::BondHistoricalExecutionListener(BondHistoricalExecutionService* _historicalService)
  : historicalService(_historicalService) {}

void BondHistoricalExecutionListener::ProcessAdd(ExecutionOrder<Bond> &data) {
  historicalService->OnMessage(data);
}

void BondHistoricalExecutionListener::ProcessRemove(ExecutionOrder<Bond> &data) {}

void BondHistoricalExecutionListener::ProcessUpdate(ExecutionOrder<Bond> &data) {
  historicalService->OnMessage(data);
}

// BondHistoricalStreamingListener implementation
BondHistoricalStreamingListener::BondHistoricalStreamingListener(BondHistoricalStreamingService* _historicalService)
  : historicalService(_historicalService) {}

void BondHistoricalStreamingListener::ProcessAdd(PriceStream<Bond> &data) {
  try {
    if (historicalService != nullptr) {
      historicalService->OnMessage(data);
    }
  } catch (const exception& e) {
    cerr << "Error in BondHistoricalStreamingListener: " << e.what() << endl;
  } catch (...) {
    cerr << "Unknown error in BondHistoricalStreamingListener" << endl;
  }
}

void BondHistoricalStreamingListener::ProcessRemove(PriceStream<Bond> &data) {}

void BondHistoricalStreamingListener::ProcessUpdate(PriceStream<Bond> &data) {
  historicalService->OnMessage(data);
}

// BondHistoricalInquiryListener implementation
BondHistoricalInquiryListener::BondHistoricalInquiryListener(BondHistoricalInquiryService* _historicalService)
  : historicalService(_historicalService) {}

void BondHistoricalInquiryListener::ProcessAdd(Inquiry<Bond> &data) {
  historicalService->OnMessage(data);
}

void BondHistoricalInquiryListener::ProcessRemove(Inquiry<Bond> &data) {}

void BondHistoricalInquiryListener::ProcessUpdate(Inquiry<Bond> &data) {
  historicalService->OnMessage(data);
}

