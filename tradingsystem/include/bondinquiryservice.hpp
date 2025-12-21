/**
 * bondinquiryservice.hpp
 * Bond Inquiry Service declarations
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef BOND_INQUIRY_SERVICE_HPP
#define BOND_INQUIRY_SERVICE_HPP

#include "soa.hpp"
#include "inquiryservice.hpp"
#include "bonds.hpp"
#include "connectors.hpp"
#include <map>
#include <vector>

using namespace std;

/**
 * Bond Inquiry Service
 * Note: Base class has methods with = 0 but not marked virtual, so we work around this
 */
class BondInquiryService : public Service<string, Inquiry<Bond>> {
private:
  map<string, Inquiry<Bond>> inquiries;
  vector<ServiceListener<Inquiry<Bond>>*> listeners;
  Connector<Inquiry<Bond>>* connector;
  
public:
  // Get data on our service given a key
  virtual Inquiry<Bond>& GetData(string key) override;
  
  // The callback that a Connector should invoke for any new or updated data
  virtual void OnMessage(Inquiry<Bond> &data) override;
  
  // Add a listener to the Service
  virtual void AddListener(ServiceListener<Inquiry<Bond>> *listener) override;
  
  // Get all listeners on the Service
  virtual const vector<ServiceListener<Inquiry<Bond>>*>& GetListeners() const override;
  
  // Send a quote back to the client
  void SendQuote(const string &inquiryId, double price);
  
  // Reject an inquiry from the client
  void RejectInquiry(const string &inquiryId);
  
  void SetConnector(Connector<Inquiry<Bond>>* _connector);
};

/**
 * File connector for reading inquiries from inquiries.txt
 */
class BondInquiryFileConnector : public FileConnector<Inquiry<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondInquiryFileConnector(const string& filename, BondInquiryService* service,
                          const map<string, Bond>& _bonds, int port);
  
  void ReadAndPublish() override;
};

/**
 * Inquiry Connector that handles quote workflow
 */
class BondInquiryConnector : public Connector<Inquiry<Bond>> {
private:
  BondInquiryService* inquiryService;
  
public:
  BondInquiryConnector(BondInquiryService* _inquiryService);
  
  virtual void Publish(Inquiry<Bond> &data) override;
};

/**
 * Socket connector for receiving inquiries from file_publisher process
 */
class BondInquirySocketConnector : public SocketSubscriberConnector<Inquiry<Bond>> {
private:
  map<string, Bond> bonds;
  
public:
  BondInquirySocketConnector(const string& host, int port, BondInquiryService* service,
                             const map<string, Bond>& _bonds);
  
  void ConnectAndSubscribe() override;
};

#endif
