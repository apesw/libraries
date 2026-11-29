#ifndef CRAWL_CONFIG_HPP
#define CRAWL_CONFIG_HPP

#include "data_constraints.hpp"

#include <string>


/**
 * @struct CrawlConfig
 * @brief Configuration for crawler execution
 *
 * Encapsulates all crawler parameters
 */
struct CrawlConfig {
    // Basic crawling parameters
    std::string query;              // Search query
    int maxPages = 20;          // Maximum pages to crawl
    int maxDepth = 2;           // Maximum link depth to follow
    
    // Rate limiting
    int pageDelayMs = 1500;     // Delay between page requests (ms)
    bool respectRobotsTxt = true;
    
    // Output configuration
    std::string outputPath;         // Where to save collected data
    bool autoSaveInterval = 5;  // Auto-save every N pages
    
    // Validation & filtering
    bool validateOnCollection = true;
    bool deduplicationEnabled = true;
    int minContentSize = 100;   // Minimum characters in content
    int maxContentSize = 2000000; // Maximum characters
    
    // Data constraints for rate-limiting
    DataConstraints constraints;
    
    // Source specification
    std::string source = "wikipedia";  // Default to Wikipedia
    
    // Validation
    bool isValid() const {
        return !query.empty() && maxPages > 0 && pageDelayMs > 0;
    }
};

#endif // CRAWL_CONFIG_HPP