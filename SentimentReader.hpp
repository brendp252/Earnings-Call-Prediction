// Declaration of SentimentReader class, which holds earnings call data.

#ifndef SENTIMENTREADER_HPP
#define SENTIMENTREADER_HPP

#include "utils.hpp"
#include <fstream>
#include <unordered_set>
#include <unordered_map>


// WordCounts struct for tracking the number of positive/negative calls
// that contain a given word.
// Also tracks negOdds of word being positive/negative given training data.
// Value type in "vocab" map within SentimentReader class.
struct WordCounts {
    size_t pos = 0;
    size_t neg = 0;
    double negOdds = 0.0;
}; // WordCounts


// SentimentReader class for training/predicting based on earnings call data.
class SentimentReader {
public:
    // Reads command-line options.    
    void getOptions(int argc, char** argv);


    // Reads in words from earnings call training set.
    void readCalls();
    

    // Predicts price movement following given earnings call.
    void predict() const;
private:
    void readCall(const std::string& callFile) {
        // Create valid ifstream for earnings call file
        std::ifstream is(callFile);
        if (is.fail()) printError(Error::InvalidCallFile);
        ++totalCalls;

        // Read in whether call was followed by positive/negative movement
        std::string word;
        is >> word;
        if (word != "Positive" && word != "Negative") printError(Error::InvalidLabel);

        // Stop list for common words that do not reflect sentiment
        static const std::unordered_set<std::string> stopList ({
            "the", "and", "to", "in", "for", "with", "by", "on",
            "or", "as", "from", "of", "is", "are", "was", "a", 
            "this", "that", "will", "which", "our", "we",
            "net", "operating", "business"
        });

        // Set to check for duplicates of words within call
        std::unordered_set<std::string> seen;

        // Read in words into vocab based on positive/negative status
        if (word == "Positive") {
            ++totalPosCalls;
            while (is >> word) {
                std::string modifiedWord = lowerAndStrip(word);
                if (!modifiedWord.empty() && stopList.find(modifiedWord) == stopList.end() 
                    && seen.find(modifiedWord) == seen.end()) {
                    ++totalPosWords;
                    vocab[modifiedWord].pos++;
                    seen.insert(modifiedWord);
                } // if
            } // while
        } else {
            while (is >> word) {
                std::string modifiedWord = lowerAndStrip(word);
                if (!modifiedWord.empty() && stopList.find(modifiedWord) == stopList.end() 
                    && seen.find(modifiedWord) == seen.end()) {
                    ++totalNegWords;
                    vocab[modifiedWord].neg++;
                    seen.insert(modifiedWord);
                } // if
            } // while
        } // if-else
    } // readCall()


    std::unordered_map<std::string, WordCounts> vocab;
    std::string readFile = "";
    std::string predictFile = "";
    size_t totalCalls = 0;
    size_t totalPosCalls = 0;
    size_t totalPosWords = 0;
    size_t totalNegWords = 0;
}; // SentimentReader

#endif // SENTIMENTREADER_HPP