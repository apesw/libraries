#ifndef DATA_SOURCE_INTERFACE_H
#define DATA_SOURCE_INTERFACE_H

#include <string>
#include <vector>
#include <map>

enum class DataSourceType {
    FileSystem,
    RemoteAPI,
    Database,
    Stream,
    Custom
};

struct DataSourceConfig {
    std::string sourceName;
    DataSourceType sourceType;
    std::string sourceLocation;
    std::map<std::string, std::string> additionalConfig;
};

struct DataBatch {
    std::vector<std::string> data;
    int batchNumber = 0;
    int totalBatches = 0;
    int itemCount = 0;
    bool isLastBatch = false;
};

class IDataSource {
    public:
        virtual ~IDataSource() = default;

        virtual bool configure(const DataSourceConfig &config) = 0;
        virtual bool connect() = 0;
        virtual bool disconnect() = 0;
        virtual bool isConnected() const = 0;
        
        virtual DataBatch fetchNextBatch(int batchSize = 32) = 0;
        virtual void reset() = 0;
        
        virtual std::string getSourceName() const = 0;
        virtual DataSourceType getSourceType() const = 0;
        virtual int getTotalItemCount() const { return -1; }
        
        virtual std::string getLastError() const { return ""; }
};

#endif // DATA_SOURCE_INTERFACE_H
