/**
 * connectors.hpp
 * Defines Connector classes for file and socket communication
 *
 * @author Tian Tian
 * @course MTH 9815 - Software Engineering for Finance
 * @institution Baruch College, MFE Program
 */

#ifndef CONNECTORS_HPP
#define CONNECTORS_HPP

#include "soa.hpp"
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <thread>
#include <chrono>
#include <iomanip>
#include <ctime>

using namespace std;

/**
 * Get current timestamp in milliseconds
 */
inline string GetTimestamp() {
  auto now = chrono::system_clock::now();
  auto time = chrono::system_clock::to_time_t(now);
  auto ms = chrono::duration_cast<chrono::milliseconds>(
    now.time_since_epoch()) % 1000;
  
  ostringstream oss;
  oss << put_time(localtime(&time), "%Y-%m-%d %H:%M:%S");
  oss << '.' << setfill('0') << setw(3) << ms.count();
  return oss.str();
}

/**
 * Base file connector for reading from files
 */
template<typename V>
class FileConnector : public Connector<V> {
protected:
  string filename;
  Service<string, V>* service;
  int port;
  
public:
  FileConnector(const string& _filename, Service<string, V>* _service, int _port = 0)
    : filename(_filename), service(_service), port(_port) {}
  
  virtual void Publish(V &data) override {
    // File connectors typically don't publish
  }
  
  virtual void ReadAndPublish() = 0;
};

/**
 * Socket publisher connector
 */
template<typename V>
class SocketPublisherConnector : public Connector<V> {
protected:
  int port;
  int sockfd;
  struct sockaddr_in serv_addr;
  
public:
  SocketPublisherConnector(int _port) : port(_port) {
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
      cerr << "Error creating socket" << endl;
      return;
    }
    
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    serv_addr.sin_addr.s_addr = INADDR_ANY;
    
    if (bind(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
      cerr << "Error binding socket on port " << port << endl;
      close(sockfd);
      return;
    }
    
    listen(sockfd, 5);
  }
  
  virtual void Publish(V &data) override {
    // Serialize and send data via socket
    // This will be implemented by specific connectors
  }
  
  int GetSocket() const { return sockfd; }
  
  ~SocketPublisherConnector() {
    if (sockfd >= 0) close(sockfd);
  }
};

/**
 * Socket subscriber connector
 */
template<typename V>
class SocketSubscriberConnector : public Connector<V> {
protected:
  string host;
  int port;
  Service<string, V>* service;
  
public:
  SocketSubscriberConnector(const string& _host, int _port, Service<string, V>* _service)
    : host(_host), port(_port), service(_service) {}
  
  virtual void Publish(V &data) override {
    // Subscriber connectors don't publish
  }
  
  virtual void ConnectAndSubscribe() {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
      cerr << "Error creating socket" << endl;
      return;
    }
    
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(port);
    inet_pton(AF_INET, host.c_str(), &serv_addr.sin_addr);
    
    if (connect(sockfd, (struct sockaddr *)&serv_addr, sizeof(serv_addr)) < 0) {
      cerr << "Error connecting to " << host << ":" << port << endl;
      close(sockfd);
      return;
    }
    
    // Read data and call service->OnMessage()
    // This will be implemented by specific connectors
    close(sockfd);
  }
};


/**
 * File writer connector for historical data
 */
template<typename V>
class FileWriterConnector : public Connector<V> {
protected:
  string filename;
  ofstream file;
  
public:
  FileWriterConnector(const string& _filename) : filename(_filename) {
    file.open(filename, ios::app);
  }
  
  virtual void Publish(V &data) override {
    try {
      if (file.is_open()) {
        file << GetTimestamp() << ",";
        // Serialize data - to be implemented by specific connectors
        file << endl;
        file.flush();
      }
    } catch (const exception& e) {
      cerr << "Error in FileWriterConnector::Publish: " << e.what() << endl;
    } catch (...) {
      cerr << "Unknown error in FileWriterConnector::Publish" << endl;
    }
  }
  
  ~FileWriterConnector() {
    if (file.is_open()) file.close();
  }
};

#endif

