// Implementation of SentimentReader class.

#include "SentimentReader.hpp"
#include <getopt.h>
#include <cmath>


void SentimentReader::getOptions(int argc, char** argv) {
    int optionIndex = 0, option = 0;

    // Don't display getopt error messages about options
    opterr = false;

    // Use getopt to find command line options
    struct option longOpts[] = {{ "read", required_argument, nullptr, 'r' },
                                { "predict", required_argument, nullptr, 'p' },
                                { "help", no_argument, nullptr, 'h' },
                                { nullptr, 0, nullptr, '\0' }};
    
    while ((option = getopt_long(argc, argv, "r:p:h", longOpts, &optionIndex)) != -1) {
        switch (option) {
            case 'r':
                readFile = optarg;
                break;

            case 'p':
                predictFile = optarg;
                break;

            case 'h':
                printHelp();

            default:
                printError(Error::UnknownCLIOption);
        } // switch
    } // while

    if (readFile.empty()) printError(Error::NoCallFileList);
    if (predictFile.empty()) printError(Error::NoPredictFile); 
} // getOptions()


void SentimentReader::readCalls() {
    // Create valid ifstream for read file
    std::ifstream is(readFile);
    if (is.fail()) printError(Error::InvalidCallFileList);
    
    // Read in each call in read file
    std::string callFile;
    while (is >> callFile) {
        readCall(callFile);
    } // while
    if (totalCalls == 0) printError(Error::EmptyCallFileList);

    // After reading in all words, pre-compute their (negative) odds
    const int ALPHA = 1; // For Laplace smoothing

    // Prune "rare" words in our vocab
    const size_t MIN_CALLS = 5;
    for (auto it = vocab.begin(); it != vocab.end(); ) {
        if (it->second.pos + it->second.neg < MIN_CALLS) {
            totalPosWords -= it->second.pos;
            totalNegWords -= it->second.neg;
            it = vocab.erase(it);
        } else {
            ++it;
        } // if-else
    } // for it

    const double NUM_FEATURES = static_cast<double>(vocab.size()); // For Laplace smoothing
    const double LOG_POS_PROD_DENOM = std::log(static_cast<double>(totalPosWords) + ALPHA * NUM_FEATURES);
    const double LOG_NEG_PROD_DENOM = std::log(static_cast<double>(totalNegWords) + ALPHA * NUM_FEATURES);
    for (auto& [word, wordData] : vocab) {
        wordData.negOdds = std::log(static_cast<double>(wordData.neg + ALPHA)) 
                        - std::log(static_cast<double>(wordData.pos + ALPHA)) 
                        + LOG_POS_PROD_DENOM - LOG_NEG_PROD_DENOM;
    } // for [word, wordData]
} // readCalls()


void SentimentReader::predict() const {
    // Create valid ifstream for predict file
    std::ifstream is(predictFile);
    if (is.fail()) printError(Error::InvalidCallFile);

    // Get prior odds
    double negLogOdds = std::log(static_cast<double>(totalCalls - totalPosCalls) / static_cast<double>(totalPosCalls));

    // Set to check for duplicates of words within call
    std::unordered_set<std::string> seen;

    // If a word in the predict file is in the training set,
    // add in its negative log odds
    std::string word;
    while (is >> word) {
        std::string modifiedWord = lowerAndStrip(word);
        if (seen.find(modifiedWord) == seen.end()) {
            auto it = vocab.find(modifiedWord);
            if (it != vocab.end()) negLogOdds += it->second.negOdds;
            seen.insert(modifiedWord);
        } // if
    } // for word

    // Calculate final probability and print prediction information
    double posProb = 1.0 / (1.0 + std::exp(negLogOdds));
    std::cout << "Total calls read: " << totalCalls
              << " (" << totalPosCalls << " positive, "
              << totalCalls - totalPosCalls << " negative)" << '\n'
              << "Log-odds: " << -1 * negLogOdds << '\n'
              << "Probability of positive movement: " << posProb << '\n'
              << "Probability of negative movement: " << 1 - posProb << '\n'
              << "Recommendation: ";
    posProb > 0.5 ? std::cout << "Buy\n" : std::cout << "Sell\n";
} // predict()
