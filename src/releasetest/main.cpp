// Copyright (c) 2026, The DeroGold Developers
//
// Release compatibility tests for policy that must remain stable across
// wallet and daemon changes.

#include "common/CryptoNoteTools.h"
#include "config/CryptoNoteConfig.h"
#include "cryptonotecore/Currency.h"
#include "cryptonotecore/DatabaseBlockchainCacheFactory.h"
#include "cryptonotecore/ForkChoice.h"
#include "cryptonotecore/IBlockchainCache.h"
#include "cryptonotecore/RocksDBWrapper.h"
#include "cryptonotecore/TransactionPoolPolicy.h"
#include "cryptonoteprotocol/BlockRelayPolicy.h"
#include "logging/ConsoleLogger.h"
#include "zedwallet++/SweepMath.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

namespace
{
    int failures = 0;

    void check(const bool condition, const std::string &description)
    {
        if (!condition)
        {
            std::cerr << "FAIL: " << description << '\n';
            ++failures;
        }
    }

    Crypto::Hash hashWithFirstByte(const uint8_t value)
    {
        Crypto::Hash hash {};
        reinterpret_cast<uint8_t *>(&hash)[0] = value;
        return hash;
    }

    void testSweepMath()
    {
        using Sweep::calculateChunk;

        check(!calculateChunk(1000, 1000, 10, 1, 0, true).possible, "sweep rejects divider zero");
        check(!calculateChunk(10, 10, 10, 1, 1, true).possible, "sweep rejects fee-only balance");

        const auto exactSweep = calculateChunk(1000, 1000, 100, 900, 1, true);
        check(exactSweep.possible && exactSweep.amount == 900 && exactSweep.walletCost == 1000,
              "sweep deducts fee from the amount at the exact minimum");

        const auto partialSweep = calculateChunk(2000, 1000, 100, 1, 2, true);
        check(partialSweep.possible && partialSweep.amount == 400 && partialSweep.walletCost == 500,
              "sweep respects spendable balance and divider");

        const auto send = calculateChunk(900, 1000, 100, 1, 1, false);
        check(send.possible && send.amount == 900 && send.walletCost == 1000, "normal send pays fee on top");
        check(!calculateChunk(901, 1000, 100, 901, 1, false).possible,
              "normal send rejects an amount below minimum after reserving fee");
    }

    void testTransactionPoolPolicy()
    {
        const Crypto::Hash lowHash = hashWithFirstByte(1);
        const Crypto::Hash highHash = hashWithFirstByte(2);

        check(CryptoNote::TransactionPoolPolicy::hasHigherPriority(20, 200, highHash, 10, 100, lowHash),
              "absolute fee outranks receive time");
        check(!CryptoNote::TransactionPoolPolicy::hasHigherPriority(10, 100, lowHash, 20, 200, highHash),
              "priority comparison is asymmetric by fee");
        check(CryptoNote::TransactionPoolPolicy::hasHigherPriority(10, 100, highHash, 10, 200, lowHash),
              "older equal-fee transaction wins");
        check(CryptoNote::TransactionPoolPolicy::hasHigherPriority(10, 100, lowHash, 10, 100, highHash),
              "hash gives deterministic equal-fee/equal-time order");
        check(!CryptoNote::TransactionPoolPolicy::hasHigherPriority(10, 100, lowHash, 10, 100, lowHash),
              "priority comparison is irreflexive");

        check(!CryptoNote::TransactionPoolPolicy::isExpired(99, 100, 10), "future receive time is not expired");
        check(!CryptoNote::TransactionPoolPolicy::isExpired(109, 100, 10), "transaction lives before timeout");
        check(CryptoNote::TransactionPoolPolicy::isExpired(110, 100, 10), "transaction expires at timeout");
        check(CryptoNote::TransactionPoolPolicy::isRecentlyDeleted(99, 100, 10),
              "clock rollback keeps deletion quarantine");
        check(CryptoNote::TransactionPoolPolicy::isRecentlyDeleted(109, 100, 10),
              "deletion quarantine remains before timeout");
        check(!CryptoNote::TransactionPoolPolicy::isRecentlyDeleted(110, 100, 10),
              "deletion quarantine ends at timeout");
    }

    void testHistoricalFusionBoundaries()
    {
        auto logger = std::make_shared<Logging::ConsoleLogger>(Logging::FATAL);
        const CryptoNote::Currency currency = CryptoNote::CurrencyBuilder(logger).currency();
        const std::vector<uint64_t> inputs(12, 100000);
        const std::vector<uint64_t> noFeeOutputs {200000, 1000000};
        const std::vector<uint64_t> feeWindowOutputs {200000};
        const size_t smallTransaction = 1000;

        const uint32_t feeStart = CryptoNote::parameters::FUSION_FEE_V1_HEIGHT;
        const uint32_t feeEnd = CryptoNote::parameters::FUSION_FEE_V1_EXIT_HEIGHT;

        check(currency.isFusionTransaction(inputs, noFeeOutputs, smallTransaction, feeStart - 1),
              "historical fusion validates immediately before fee window");
        check(currency.isFusionTransaction(inputs, feeWindowOutputs, smallTransaction, feeStart),
              "historical fusion validates at fee-window start");
        check(currency.isFusionTransaction(inputs, feeWindowOutputs, smallTransaction, feeEnd - 1),
              "historical fusion validates at final fee-window block");
        check(currency.isFusionTransaction(inputs, noFeeOutputs, smallTransaction, feeEnd),
              "historical fusion validates at fee-window exit");
        check(!currency.isFusionTransaction(inputs, feeWindowOutputs, smallTransaction, feeEnd),
              "fee-window interpretation does not leak past exit height");
    }

    void testCompetingChainPolicy()
    {
        const auto lowerHash = hashWithFirstByte(0x10);
        const auto higherHash = hashWithFirstByte(0x20);
        const uint32_t activationHeight = CryptoNote::parameters::DETERMINISTIC_FORK_CHOICE_HEIGHT;

        check(!CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  100, 100, activationHeight - 1, higherHash, lowerHash),
              "equal-work branch preserves first-seen consensus before activation");
        check(CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  100, 100, activationHeight, higherHash, lowerHash),
              "lower first-divergent hash wins equal work at activation");
        check(!CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  100, 100, activationHeight, lowerHash, higherHash),
              "higher first-divergent hash loses equal work at activation");
        check(!CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  100, 100, activationHeight, lowerHash, lowerHash),
              "identical first-divergent hashes do not trigger a switch");
        check(!CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  101, 100, activationHeight, higherHash, lowerHash),
              "lower-work branch cannot replace main chain");
        check(CryptoNote::ForkChoice::shouldSwitchToCandidate(
                  100, 101, activationHeight, lowerHash, higherHash),
              "strictly greater cumulative work replaces main chain");
        check(CryptoNote::parameters::SOFTWARE_SUPPORTED_FORK_INDEX
                  == CryptoNote::parameters::DETERMINISTIC_FORK_CHOICE_FORK_INDEX,
              "software advertises support through fork index 11");
        check(CryptoNote::parameters::FORK_HEIGHTS[CryptoNote::parameters::DETERMINISTIC_FORK_CHOICE_FORK_INDEX]
                  == 3000000,
              "deterministic fork choice activates at block 3000000");
        check(CryptoNote::P2P_CURRENT_VERSION == 11 && CryptoNote::P2P_MINIMUM_VERSION == 11,
              "upgraded daemons advertise protocol 11");
        check(CryptoNote::minimumPeerVersion(activationHeight) == 9
                  && CryptoNote::minimumPeerVersion(activationHeight + 1) == 11
                  && CryptoNote::minimumPeerVersion(activationHeight + 2) == 11,
              "legacy handshakes close once local tip reaches fork 11");

        using CryptoNote::error::AddBlockErrorCode;
        check(CryptoNote::BlockRelayPolicy::shouldRelay(AddBlockErrorCode::ADDED_TO_MAIN),
              "new main-chain block is relayed");
        check(CryptoNote::BlockRelayPolicy::shouldRelay(AddBlockErrorCode::ADDED_TO_ALTERNATIVE),
              "new validated alternative block is relayed");
        check(CryptoNote::BlockRelayPolicy::shouldRelay(AddBlockErrorCode::ADDED_TO_ALTERNATIVE_AND_SWITCHED),
              "chain-switching block is relayed");
        check(!CryptoNote::BlockRelayPolicy::shouldRelay(AddBlockErrorCode::ALREADY_EXISTS),
              "known block is not relayed again");
        check(!CryptoNote::BlockRelayPolicy::shouldRelay(AddBlockErrorCode::REJECTED_AS_ORPHANED),
              "unvalidated orphan is not relayed");
    }

    Crypto::Hash appendFixtureBlock(
        CryptoNote::IBlockchainCache &chain,
        const CryptoNote::Currency &currency,
        const uint32_t salt)
    {
        CryptoNote::BlockTemplate block = currency.genesisBlock();
        block.previousBlockHash = chain.getTopBlockHash();
        block.timestamp += salt;
        block.nonce += salt;
        block.baseTransaction.unlockTime += salt;

        CryptoNote::RawBlock rawBlock;
        rawBlock.block = CryptoNote::toBinaryArray(block);
        const size_t blockSize = rawBlock.block.size();

        chain.pushBlock(
            CryptoNote::CachedBlock(block),
            {},
            CryptoNote::TransactionValidatorState {},
            blockSize,
            0,
            1,
            std::move(rawBlock));
        return CryptoNote::getObjectHash(block.baseTransaction);
    }

    void testGenesisOnlyRestart()
    {
        namespace fs = std::filesystem;
        const auto nonce = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        const auto dir = fs::temp_directory_path() / ("derogold-genesis-test-" + std::to_string(nonce));
        if (!fs::create_directory(dir))
        {
            check(false, "create a fresh genesis test directory");
            return;
        }

        try
        {
            auto logger = std::make_shared<Logging::ConsoleLogger>(Logging::FATAL);
            const auto currency = CryptoNote::CurrencyBuilder(logger).currency();
            const auto genesisTx = CryptoNote::getObjectHash(currency.genesisBlock().baseTransaction);

            for (int pass = 0; pass < 2; ++pass)
            {
                CryptoNote::DataBaseConfig config(dir.string(), 1, 64, 16, 16, 16, false, false);
                CryptoNote::RocksDBWrapper database(logger, std::move(config));
                database.init();
                {
                    CryptoNote::DatabaseBlockchainCacheFactory factory(database, logger);
                    auto chain = factory.createRootBlockchainCache(currency);
                    check(chain->getTopBlockIndex() == 0, "genesis is the only block");
                    std::vector<uint32_t> indexes;
                    check(chain->getTransactionGlobalIndexes(genesisTx, indexes) && indexes == std::vector<uint32_t> {0},
                          "genesis reward keeps global index zero across restart");

                    if (pass == 1)
                    {
                        // This fixture reuses the genesis amount with a distinct coinbase transaction.
                        const auto nextTx = appendFixtureBlock(*chain, currency, 1);
                        indexes.clear();
                        check(chain->getTransactionGlobalIndexes(nextTx, indexes) && indexes == std::vector<uint32_t> {1},
                              "next reward of the same amount gets global index one");
                    }
                }
                database.shutdown();
            }
        }
        catch (const std::exception &error)
        {
            check(false, std::string("genesis restart fixture failed: ") + error.what());
        }

        std::error_code cleanupError;
        fs::remove_all(dir, cleanupError);
        check(!cleanupError, "genesis restart fixture removes its temporary database");
    }

    void testRewindCanResumeInSameProcess()
    {
        namespace fs = std::filesystem;

        const auto nonce = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        const fs::path dataDirectory =
            fs::temp_directory_path() / ("derogold-rewind-test-" + std::to_string(nonce));
        std::error_code cleanupError;
        fs::remove_all(dataDirectory, cleanupError);
        fs::create_directories(dataDirectory);

        try
        {
            auto logger = std::make_shared<Logging::ConsoleLogger>(Logging::FATAL);
            const CryptoNote::Currency currency = CryptoNote::CurrencyBuilder(logger).currency();
            CryptoNote::DataBaseConfig config(dataDirectory.string(), 1, 64, 16, 16, 16, false, false);
            CryptoNote::RocksDBWrapper database(logger, std::move(config));
            database.init();

            {
                CryptoNote::DatabaseBlockchainCacheFactory factory(database, logger);
                auto chain = factory.createRootBlockchainCache(currency);

                appendFixtureBlock(*chain, currency, 1);
                appendFixtureBlock(*chain, currency, 2);
                appendFixtureBlock(*chain, currency, 3);

                const Crypto::Hash retainedHash = chain->getBlockHash(1);
                chain->rewind(2);

                check(chain->getTopBlockIndex() == 1, "rewind removes the requested height and tail");
                check(chain->getTopBlockHash() == retainedHash, "rewind retains the expected canonical tip");
                check(chain->getChildCount() == 0, "rewind does not retain the discarded tail as a child chain");

                appendFixtureBlock(*chain, currency, 100);

                check(chain->getTopBlockIndex() == 2, "rewound cache accepts a replacement block immediately");
                check(chain->getChildCount() == 0, "replacement block remains on the main cache after rewind");
            }

            database.shutdown();
        }
        catch (const std::exception &error)
        {
            check(false, std::string("rewind resume fixture completes without exception: ") + error.what());
        }

        fs::remove_all(dataDirectory, cleanupError);
        check(!cleanupError, "rewind resume fixture removes its temporary database");
    }

    void testConfiguredPowMap()
    {
        using namespace CryptoNote::parameters;
        check(CryptoNote::HASHING_ALGORITHMS_BY_BLOCK_VERSION.size() == 7, "PoW map covers all seven block versions");

        const auto &input = Common::fromHex("0100fb8e8ac805899323371bb790db19218afd8db8e3755d8b90f39b3d5506a9abce4fa912244500000000ee8146d49fa93ee724deb57d12cbc6c6f3b924d946127c7a97418f9348828f0f02");
        const std::vector<std::pair<uint8_t, std::string>> expected = {
            {1, "1b606a3f4a07d6489a1bcd07697bd16696b61c8ae982f61a90160f4e52828a7f"},
            {2, "1b606a3f4a07d6489a1bcd07697bd16696b61c8ae982f61a90160f4e52828a7f"},
            {3, "1b606a3f4a07d6489a1bcd07697bd16696b61c8ae982f61a90160f4e52828a7f"},
            {4, "87c4e570653eb4c2b42b7a0d546559452dfab573b82ec52f152b7ff98e79446f"},
            {5, "b2172ec9466e1aee70ec8572a14c233ee354582bcb93f869d429744de5726a26"},
            {6, "b2172ec9466e1aee70ec8572a14c233ee354582bcb93f869d429744de5726a26"},
            {7, "38591572f820d4de253cf55a2192b622b0289e2e5c3616e61e787a8fe462ec5a"},
        };

        for (const auto &[version, expectedHex] : expected)
        {
            const auto algorithm = CryptoNote::HASHING_ALGORITHMS_BY_BLOCK_VERSION.find(version);
            check(algorithm != CryptoNote::HASHING_ALGORITHMS_BY_BLOCK_VERSION.end(), "PoW algorithm exists for version " + std::to_string(version));
            if (algorithm == CryptoNote::HASHING_ALGORITHMS_BY_BLOCK_VERSION.end())
            {
                continue;
            }
            Crypto::Hash actual {};
            algorithm->second(input.data(), input.size(), actual);
            check(Common::podToHex(actual) == expectedHex, "configured PoW vector for version " + std::to_string(version));
        }
    }
}

int main()
{
    testSweepMath();
    testTransactionPoolPolicy();
    testHistoricalFusionBoundaries();
    testCompetingChainPolicy();
    testGenesisOnlyRestart();
    testRewindCanResumeInSameProcess();
    testConfiguredPowMap();

    if (failures != 0)
    {
        std::cerr << failures << " release compatibility test(s) failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All release compatibility tests passed\n";
    return EXIT_SUCCESS;
}
