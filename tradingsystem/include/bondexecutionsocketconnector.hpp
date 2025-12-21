/**
 * bondexecutionsocketconnector.hpp
 * Socket publisher connector for Execution service declarations
 */

#ifndef BOND_EXECUTION_SOCKET_CONNECTOR_HPP
#define BOND_EXECUTION_SOCKET_CONNECTOR_HPP

#include "connectors.hpp"
#include "executionservice.hpp"
#include "bonds.hpp"
#include <string>

using namespace std;

/**
 * Socket publisher connector for Execution orders
 */
class BondExecutionSocketConnector : public Connector<ExecutionOrder<Bond>> {
private:
  int port;
  int sockfd;
  bool connected;
  
public:
  BondExecutionSocketConnector(int _port);
  
  virtual void Publish(ExecutionOrder<Bond> &data) override;
  
  ~BondExecutionSocketConnector();
};

#endif
