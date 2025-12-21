/**
 * bondstreamingsocketconnector.hpp
 * Socket publisher connector for Streaming service declarations
 */

#ifndef BOND_STREAMING_SOCKET_CONNECTOR_HPP
#define BOND_STREAMING_SOCKET_CONNECTOR_HPP

#include "connectors.hpp"
#include "streamingservice.hpp"
#include "bonds.hpp"
#include <string>

using namespace std;

/**
 * Socket publisher connector for Price streams
 */
class BondStreamingSocketConnector : public Connector<PriceStream<Bond>> {
private:
  int port;
  int sockfd;
  bool connected;
  
public:
  BondStreamingSocketConnector(int _port);
  
  virtual void Publish(PriceStream<Bond> &data) override;
  
  ~BondStreamingSocketConnector();
};

#endif
