/**
 * bondhistoricaldataservice.hpp
 * Bond Historical Data Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_HISTORICAL_DATA_SERVICE_HPP
#define BOND_HISTORICAL_DATA_SERVICE_HPP

#include "soa.hpp"
#include "positionservice.hpp"
#include "riskservice.hpp"
#include "executionservice.hpp"
#include "streamingservice.hpp"
#include "inquiryservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include "bondpositionservice.hpp"
#include "bondriskservice.hpp"
#include <map>
#include <fstream>
#include <string>
#include <vector>

using namespace std;

/**
 * Specialized connector for Position historical data with fractional notation
 */
class BondHistoricalPositionConnector : public Connector<Position<Bond>> {
private:
  string filename;
  ofstream file;
  BondPositionService* positionService;  // Need access to get per-book and aggregate positions
  
public:
  BondHistoricalPositionConnector(const string& _filename, BondPositionService* _positionService);
  
  virtual void Publish(Position<Bond> &data) override;
  
  ~BondHistoricalPositionConnector();
};

/**
 * Bond Historical Data Service for Positions
 * Note: HistoricalDataService base class has incorrect inheritance, so we implement Service directly
 */
class BondHistoricalPositionService : public Service<string, Position<Bond>> {
private:
  BondHistoricalPositionConnector* connector;
  
public:
  BondHistoricalPositionService(const string& filename, BondPositionService* positionService);
  
  virtual Position<Bond>& GetData(string key) override;
  
  virtual void OnMessage(Position<Bond> &data) override;
  
  virtual void AddListener(ServiceListener<Position<Bond>> *listener) override;
  
  virtual const vector<ServiceListener<Position<Bond>>*>& GetListeners() const override;
  
  void PersistData(string persistKey, const Position<Bond>& data);
};

/**
 * Specialized connector for Risk historical data with fractional notation and bucketed sectors
 */
class BondHistoricalRiskConnector : public Connector<PV01<Bond>> {
private:
  string filename;
  ofstream file;
  BondRiskService* riskService;  // Need access to get bucketed risks
  
public:
  BondHistoricalRiskConnector(const string& _filename, BondRiskService* _riskService);
  
  virtual void Publish(PV01<Bond> &data) override;
  
  ~BondHistoricalRiskConnector();
};

/**
 * Bond Historical Data Service for Risk
 */
class BondHistoricalRiskService : public Service<string, PV01<Bond>> {
private:
  BondHistoricalRiskConnector* connector;
  map<string, Bond> bonds;
  
public:
  BondHistoricalRiskService(const string& filename, const map<string, Bond>& _bonds, BondRiskService* riskService);
  
  virtual PV01<Bond>& GetData(string key) override;
  
  virtual void OnMessage(PV01<Bond> &data) override;
  
  virtual void AddListener(ServiceListener<PV01<Bond>> *listener) override;
  
  virtual const vector<ServiceListener<PV01<Bond>>*>& GetListeners() const override;
  
  void PersistData(string persistKey, const PV01<Bond>& data);
};

/**
 * Specialized connector for Execution historical data with fractional notation
 */
class BondHistoricalExecutionConnector : public Connector<ExecutionOrder<Bond>> {
private:
  string filename;
  ofstream file;
  
public:
  BondHistoricalExecutionConnector(const string& _filename);
  
  virtual void Publish(ExecutionOrder<Bond> &data) override;
  
  ~BondHistoricalExecutionConnector();
};

/**
 * Bond Historical Data Service for Executions
 */
class BondHistoricalExecutionService : public Service<string, ExecutionOrder<Bond>> {
private:
  BondHistoricalExecutionConnector* connector;
  
public:
  BondHistoricalExecutionService(const string& filename);
  
  virtual ExecutionOrder<Bond>& GetData(string key) override;
  
  virtual void OnMessage(ExecutionOrder<Bond> &data) override;
  
  virtual void AddListener(ServiceListener<ExecutionOrder<Bond>> *listener) override;
  
  virtual const vector<ServiceListener<ExecutionOrder<Bond>>*>& GetListeners() const override;
  
  void PersistData(string persistKey, const ExecutionOrder<Bond>& data);
};

/**
 * Specialized connector for Streaming historical data with fractional notation
 */
class BondHistoricalStreamingConnector : public Connector<PriceStream<Bond>> {
private:
  string filename;
  ofstream file;
  
public:
  BondHistoricalStreamingConnector(const string& _filename);
  
  virtual void Publish(PriceStream<Bond> &data) override;
  
  ~BondHistoricalStreamingConnector();
};

/**
 * Bond Historical Data Service for Streaming
 */
class BondHistoricalStreamingService : public Service<string, PriceStream<Bond>> {
private:
  BondHistoricalStreamingConnector* connector;
  
public:
  BondHistoricalStreamingService(const string& filename);
  
  virtual PriceStream<Bond>& GetData(string key) override;
  
  virtual void OnMessage(PriceStream<Bond> &data) override;
  
  virtual void AddListener(ServiceListener<PriceStream<Bond>> *listener) override;
  
  virtual const vector<ServiceListener<PriceStream<Bond>>*>& GetListeners() const override;
  
  void PersistData(string persistKey, const PriceStream<Bond>& data);
};

/**
 * Specialized connector for Inquiry historical data with fractional notation
 */
class BondHistoricalInquiryConnector : public Connector<Inquiry<Bond>> {
private:
  string filename;
  ofstream file;
  
public:
  BondHistoricalInquiryConnector(const string& _filename);
  
  virtual void Publish(Inquiry<Bond> &data) override;
  
  ~BondHistoricalInquiryConnector();
};

/**
 * Bond Historical Data Service for Inquiries
 */
class BondHistoricalInquiryService : public Service<string, Inquiry<Bond>> {
private:
  BondHistoricalInquiryConnector* connector;
  
public:
  BondHistoricalInquiryService(const string& filename);
  
  virtual Inquiry<Bond>& GetData(string key) override;
  
  virtual void OnMessage(Inquiry<Bond> &data) override;
  
  virtual void AddListener(ServiceListener<Inquiry<Bond>> *listener) override;
  
  virtual const vector<ServiceListener<Inquiry<Bond>>*>& GetListeners() const override;
  
  void PersistData(string persistKey, const Inquiry<Bond>& data);
};

/**
 * Listeners for Historical Data Services
 */
class BondHistoricalPositionListener : public ServiceListener<Position<Bond>> {
private:
  BondHistoricalPositionService* historicalService;
  
public:
  BondHistoricalPositionListener(BondHistoricalPositionService* _historicalService);
  
  virtual void ProcessAdd(Position<Bond> &data) override;
  virtual void ProcessRemove(Position<Bond> &data) override;
  virtual void ProcessUpdate(Position<Bond> &data) override;
};

class BondHistoricalRiskListener : public ServiceListener<PV01<Bond>> {
private:
  BondHistoricalRiskService* historicalService;
  
public:
  BondHistoricalRiskListener(BondHistoricalRiskService* _historicalService);
  
  virtual void ProcessAdd(PV01<Bond> &data) override;
  virtual void ProcessRemove(PV01<Bond> &data) override;
  virtual void ProcessUpdate(PV01<Bond> &data) override;
};

class BondHistoricalExecutionListener : public ServiceListener<ExecutionOrder<Bond>> {
private:
  BondHistoricalExecutionService* historicalService;
  
public:
  BondHistoricalExecutionListener(BondHistoricalExecutionService* _historicalService);
  
  virtual void ProcessAdd(ExecutionOrder<Bond> &data) override;
  virtual void ProcessRemove(ExecutionOrder<Bond> &data) override;
  virtual void ProcessUpdate(ExecutionOrder<Bond> &data) override;
};

class BondHistoricalStreamingListener : public ServiceListener<PriceStream<Bond>> {
private:
  BondHistoricalStreamingService* historicalService;
  
public:
  BondHistoricalStreamingListener(BondHistoricalStreamingService* _historicalService);
  
  virtual void ProcessAdd(PriceStream<Bond> &data) override;
  virtual void ProcessRemove(PriceStream<Bond> &data) override;
  virtual void ProcessUpdate(PriceStream<Bond> &data) override;
};

class BondHistoricalInquiryListener : public ServiceListener<Inquiry<Bond>> {
private:
  BondHistoricalInquiryService* historicalService;
  
public:
  BondHistoricalInquiryListener(BondHistoricalInquiryService* _historicalService);
  
  virtual void ProcessAdd(Inquiry<Bond> &data) override;
  virtual void ProcessRemove(Inquiry<Bond> &data) override;
  virtual void ProcessUpdate(Inquiry<Bond> &data) override;
};

#endif
