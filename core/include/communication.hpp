#pragma once

#include <functional>
#include <map>
#include <string>

struct Message {
    std::string target;
    std::string type;
    std::map<std::string, std::string> data;
};

class Communication {
  public:
    using MessageSentCallback = std::function<void(const std::string& target, const std::string& type,
                                                   const std::map<std::string, std::string>& data)>;
    using MessageReceivedCallback = std::function<void(const std::string& source, const std::string& type,
                                                       const std::map<std::string, std::string>& data)>;

    Communication() {}

    void sendMessage(const std::string& target, const std::string& type,
                     const std::map<std::string, std::string>& data) {
        if (onMessageSent_)
            onMessageSent_(target, type, data);
    }

    // Callback registration
    void setMessageSentCallback(MessageSentCallback callback) {
        onMessageSent_ = callback;
    }
    void setMessageReceivedCallback(MessageReceivedCallback callback) {
        onMessageReceived_ = callback;
    }

  private:
    MessageSentCallback onMessageSent_;
    MessageReceivedCallback onMessageReceived_;
};