// Copyright (c) 2018-2021, The DeroGold Developers
// Copyright (c) 2012-2017, The CryptoNote developers, The Bytecoin developers
//
// This file is part of Bytecoin.
//
// Bytecoin is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// Bytecoin is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with Bytecoin.  If not, see <http://www.gnu.org/licenses/>.

#pragma once

#include "Currency.h"
#include "IBlockchainCache.h"
#include "common/StringView.h"
#include "cryptonotecore/UpgradeManager.h"

#include <deque>
#include <IDataBase.h>
#include <WalletTypes.h>
#include <cryptonotecore/BlockchainReadBatch.h>
#include <cryptonotecore/BlockchainWriteBatch.h>
#include <cryptonotecore/DatabaseCacheData.h>
#include <cryptonotecore/IBlockchainCacheFactory.h>
#include <cryptonotecore/FloorState.h>

namespace CryptoNote
{
    /*
     * Implementation of IBlockchainCache that uses database to store internal indexes.
     * Current implementation is designed to always be the root of blockchain, ie
     * start index is always zero, parent is always nullptr, no methods
     * do recursive calls to parent.
     */
    class DatabaseBlockchainCache : public IBlockchainCache
    {
      public:
        using BlockIndex = uint32_t;
        using GlobalOutputIndex = uint32_t;
        using Amount = uint64_t;

        /*
         * Constructs new DatabaseBlockchainCache object. Currnetly, only factories that produce
         * BlockchainCache objects as children are supported.
         */
        /* liteHeight of 0 means full storage. Above zero, blocks below that
           height are written index-only: the block bodies, transaction records,
           payment ID index and timestamp index are never stored. Permanent for
           the database, and settled once by the daemon before the cache is
           built. See LITENODE.md. */
        DatabaseBlockchainCache(
            const Currency &currency,
            IDataBase &dataBase,
            IBlockchainCacheFactory &blockchainCacheFactory,
            std::shared_ptr<Logging::ILogger> logger,
            uint32_t liteHeight = 0);

        /* 0 for a full node; otherwise the height from which full block data is
           stored. */
        uint32_t getLiteHeight() const
        {
            return liteHeight;
        }

        static bool checkDBSchemeVersion(IDataBase &dataBase, std::shared_ptr<Logging::ILogger> logger);

        /*
         * This methods splits cache, upper part (ie blocks with indexes larger than splitBlockIndex)
         * is copied to new BlockchainCache. Unfortunately, implementation requires return value to be of
         * BlockchainCache type.
         */
        std::unique_ptr<IBlockchainCache> split(uint32_t splitBlockIndex) override;

        void rewind(const uint64_t height) override;

        void pushBlock(
            const CachedBlock &cachedBlock,
            const std::vector<CachedTransaction> &cachedTransactions,
            const TransactionValidatorState &validatorState,
            size_t blockSize,
            uint64_t generatedCoins,
            uint64_t blockDifficulty,
            RawBlock &&rawBlock) override;

        virtual PushedBlockInfo getPushedBlockInfo(uint32_t index) const override;

        bool checkIfSpent(const Crypto::KeyImage &keyImage, uint32_t blockIndex) const override;

        bool checkIfSpent(const Crypto::KeyImage &keyImage) const override;

        bool isTransactionSpendTimeUnlocked(uint64_t unlockTime) const override;

        bool isTransactionSpendTimeUnlocked(uint64_t unlockTime, uint32_t blockIndex) const override;

        ExtractOutputKeysResult extractKeyOutputKeys(
            uint64_t amount,
            Common::ArrayView<uint32_t> globalIndexes,
            std::vector<Crypto::PublicKey> &publicKeys) const override;

        ExtractOutputKeysResult extractKeyOutputKeys(
            uint64_t amount,
            uint32_t blockIndex,
            Common::ArrayView<uint32_t> globalIndexes,
            std::vector<Crypto::PublicKey> &publicKeys) const override;

        ExtractOutputKeysResult extractKeyOtputIndexes(
            uint64_t amount,
            Common::ArrayView<uint32_t> globalIndexes,
            std::vector<PackedOutIndex> &outIndexes) const override;

        ExtractOutputKeysResult extractKeyOtputReferences(
            uint64_t amount,
            Common::ArrayView<uint32_t> globalIndexes,
            std::vector<std::pair<Crypto::Hash, size_t>> &outputReferences) const override;

        uint32_t getTopBlockIndex() const override;

        const Crypto::Hash &getTopBlockHash() const override;

        uint32_t getBlockCount() const override;

        bool hasBlock(const Crypto::Hash &blockHash) const override;

        uint32_t getBlockIndex(const Crypto::Hash &blockHash) const override;

        bool hasTransaction(const Crypto::Hash &transactionHash) const override;

        std::vector<uint64_t> getLastTimestamps(size_t count) const override;

        std::vector<uint64_t> getLastTimestamps(size_t count, uint32_t blockIndex, UseGenesis) const override;

        std::vector<uint64_t> getLastBlocksSizes(size_t count) const override;

        std::vector<uint64_t> getLastBlocksSizes(size_t count, uint32_t blockIndex, UseGenesis) const override;

        std::vector<uint64_t>
            getLastCumulativeDifficulties(size_t count, uint32_t blockIndex, UseGenesis) const override;

        std::vector<uint64_t> getLastCumulativeDifficulties(size_t count) const override;

        uint64_t getDifficultyForNextBlock() const override;

        uint64_t getDifficultyForNextBlock(uint32_t blockIndex) const override;

        virtual uint64_t getCurrentCumulativeDifficulty() const override;

        virtual uint64_t getCurrentCumulativeDifficulty(uint32_t blockIndex) const override;

        uint64_t getAlreadyGeneratedCoins() const override;

        uint64_t getAlreadyGeneratedCoins(uint32_t blockIndex) const override;

        uint64_t getAlreadyGeneratedTransactions(uint32_t blockIndex) const override;

        std::vector<uint64_t> getLastUnits(
            size_t count,
            uint32_t blockIndex,
            UseGenesis use,
            std::function<uint64_t(const CachedBlockInfo &)> pred) const override;

        Crypto::Hash getBlockHash(uint32_t blockIndex) const override;

        virtual std::vector<Crypto::Hash> getBlockHashes(uint32_t startIndex, size_t maxCount) const override;

        /*
         * This method always returns zero
         */
        virtual uint32_t getStartBlockIndex() const override;

        virtual size_t getKeyOutputsCountForAmount(uint64_t amount, uint32_t blockIndex) const override;

        std::tuple<bool, uint64_t> getBlockHeightForTimestamp(uint64_t timestamp) const override;

        virtual uint32_t getTimestampLowerBoundBlockIndex(uint64_t timestamp) const override;

        virtual std::unordered_map<Crypto::Hash, std::vector<uint64_t>>
            getGlobalIndexes(const std::vector<Crypto::Hash> transactionHashes) const override;

        virtual bool getTransactionGlobalIndexes(
            const Crypto::Hash &transactionHash,
            std::vector<uint32_t> &globalIndexes) const override;

        virtual size_t getTransactionCount() const override;

        virtual uint32_t getBlockIndexContainingTx(const Crypto::Hash &transactionHash) const override;

        virtual size_t getChildCount() const override;

        /*
         * This method always returns nullptr
         */
        virtual IBlockchainCache *getParent() const override;

        /*
         * This method does nothing, is here only to support full interface
         */
        virtual void setParent(IBlockchainCache *ptr) override;

        virtual void addChild(IBlockchainCache *ptr) override;

        virtual bool deleteChild(IBlockchainCache *ptr) override;

        virtual void save() override;

        virtual void load() override;

        /* --sync-from-height bootstrap support ----------------------------------- */

        /**
         * Returns the sync-floor height stored in the database, or 0 if the node
         * has not been bootstrapped from a specific height.
         */
        uint32_t getSyncFloorHeight() const;

        bool hasCompactFloorState() const { return static_cast<bool>(floorState); }

        /**
         * Injects a bootstrap anchor block at @p anchorHeight into the database.
         *
         * This creates a minimal but valid chain state at @p anchorHeight using
         * the supplied accumulated values.  Only genesis (height 0) and the anchor
         * block (height @p anchorHeight) will exist in the database afterwards.
         * Normal sync then continues from anchorHeight + 1 on-wards.
         *
         * @param anchorHeight              Height of the bootstrap block.
         * @param anchorHash                Block hash at anchorHeight (must match
         *                                  the hard-coded checkpoint for that height).
         * @param anchorTimestamp           Block timestamp at anchorHeight.
         * @param alreadyGeneratedCoins     Total coin emission through anchorHeight.
         * @param cumulativeDifficulty      Cumulative difficulty through anchorHeight.
         * @param alreadyGeneratedTransactions Total transactions through anchorHeight.
         */
        void injectBootstrapAnchor(
            uint32_t anchorHeight,
            const Crypto::Hash &anchorHash,
            uint64_t anchorTimestamp,
            uint64_t alreadyGeneratedCoins,
            uint64_t cumulativeDifficulty,
            uint64_t alreadyGeneratedTransactions,
            uint64_t windowCumulDiff,
            uint64_t anchorPrevBlockDiff,
            const uint64_t *lwmaTimestamps);  // 61-element array or nullptr

        virtual std::vector<BinaryArray> getRawTransactions(
            const std::vector<Crypto::Hash> &transactions,
            std::vector<Crypto::Hash> &missedTransactions) const override;

        virtual std::vector<BinaryArray>
            getRawTransactions(const std::vector<Crypto::Hash> &transactions) const override;

        void getRawTransactions(
            const std::vector<Crypto::Hash> &transactions,
            std::vector<BinaryArray> &foundTransactions,
            std::vector<Crypto::Hash> &missedTransactions) const override;

        virtual RawBlock getBlockByIndex(uint32_t index) const override;

        virtual BinaryArray getRawTransaction(uint32_t blockIndex, uint32_t transactionIndex) const override;

        virtual std::vector<Crypto::Hash> getTransactionHashes() const override;

        virtual std::vector<uint32_t>
            getRandomOutsByAmount(uint64_t amount, size_t count, uint32_t blockIndex) const override;

        virtual ExtractOutputKeysResult extractKeyOutputs(
            uint64_t amount,
            uint32_t blockIndex,
            Common::ArrayView<uint32_t> globalIndexes,
            std::function<
                ExtractOutputKeysResult(const CachedTransactionInfo &info, PackedOutIndex index, uint32_t globalIndex)>
                pred) const override;

        virtual std::vector<Crypto::Hash> getTransactionHashesByPaymentId(const Crypto::Hash &paymentId) const override;

        virtual std::vector<Crypto::Hash>
            getBlockHashesByTimestamps(uint64_t timestampBegin, size_t secondsCount) const override;

        virtual std::vector<RawBlock>
            getBlocksByHeight(const uint64_t startHeight, const uint64_t endHeight) const override;

        virtual std::vector<RawBlock>
            getNonEmptyBlocks(const uint64_t startHeight, const size_t blockCount) const override;

        /* Deletes raw block blobs for all block indices in [current prune floor, height).
         * Indexed data (key images, spent outputs, tx info) is preserved.
         * The new prune floor is persisted to the database. */
        void pruneRawBlocksBefore(uint32_t height) override;

        uint32_t getPruneFloor() const override;

        /* Build wallet-sync-compatible WalletBlockInfo records for the pruned height range
           [startHeight, endHeight).  Uses cached block info + cached transaction public keys
           so results survive raw-block deletion.  Returns an empty vector if the requested
           range is not pruned (i.e. raw blocks are still present) or on any error. */
        std::vector<WalletTypes::WalletBlockInfo> getPrunedWalletBlocks(uint64_t startHeight,
                                                                        uint64_t endHeight,
                                                                        bool skipCoinbaseTransactions) const;

        /* Binary-search for the lowest height >= fromHeight that has a raw block
           in the DB. Returns storageBlockCount if none found. */
        uint64_t getMinRawBlockHeight(uint64_t fromHeight) const;

      private:
        /* Fallback reconstruction using cached block info + "k" prefix tx public keys.
           Only called if "w" records are absent for a height range. */
        std::vector<WalletTypes::WalletBlockInfo> getPrunedWalletBlocksLegacy(
            uint64_t startHeight, uint64_t endHeight, bool skipCoinbaseTransactions) const;

        const Currency &currency;

        IDataBase &database;

        IBlockchainCacheFactory &blockchainCacheFactory;

        mutable std::optional<uint32_t> topBlockIndex;

        mutable std::optional<Crypto::Hash> topBlockHash;

        /* Cached prune floor (first block index whose raw data is still present).
         * Loaded lazily from the DB on first call to getPruneFloor() or
         * pruneRawBlocksBefore(). std::nullopt means "not yet loaded from DB". */
        mutable std::optional<uint32_t> m_pruneFloor;

        mutable std::optional<uint64_t> transactionsCount;

        mutable std::optional<uint32_t> keyOutputAmountsCount;

        mutable std::unordered_map<Amount, int32_t> keyOutputCountsForAmounts;

        /* Immutable pre-floor verification state. Present iff sync_floor_height is set. */
        std::unique_ptr<FloorState> floorState;

        std::vector<IBlockchainCache *> children;

        Logging::LoggerRef logger;

        std::deque<CachedBlockInfo> unitsCache;

        const size_t unitsCacheSize = 1000;

        /* 0 = full storage. Above zero, the height at and above which full block
           data is kept. */
        uint32_t liteHeight = 0;

        /* True for the heights a lite node stores index-only. Genesis is always
           excluded: the chain is anchored on it and several reads assume its
           body is present. */
        bool isLiteIndexOnlyHeight(const uint32_t blockIndex) const
        {
            return liteHeight != 0 && blockIndex != 0 && blockIndex < liteHeight;
        }

        struct ExtendedPushedBlockInfo;

        ExtendedPushedBlockInfo getExtendedPushedBlockInfo(uint32_t blockIndex) const;

        void deleteClosestTimestampBlockIndex(BlockchainWriteBatch &writeBatch, uint32_t splitBlockIndex);

        CachedBlockInfo getCachedBlockInfo(uint32_t index) const;

        std::optional<uint32_t> readLastBlockIndex() const;

        BlockchainReadResult readDatabase(BlockchainReadBatch &batch) const;

        void addSpentKeyImage(const Crypto::KeyImage &keyImage, uint32_t blockIndex);

        void pushTransaction(
            const CachedTransaction &cachedTransaction,
            uint32_t blockIndex,
            uint16_t transactionBlockIndex,
            BlockchainWriteBatch &batch,
            WalletTypes::RawTransaction *walletTxOut = nullptr);

        uint32_t updateKeyOutputCount(Amount amount, int32_t diff) const;

        void insertPaymentId(
            BlockchainWriteBatch &batch,
            const Crypto::Hash &transactionHash,
            const Crypto::Hash &paymentId);

        void insertBlockTimestamp(BlockchainWriteBatch &batch, uint64_t timestamp, const Crypto::Hash &blockHash);

        void addGenesisBlock(CachedBlock &&genesisBlock);

        enum class OutputSearchResult : uint8_t
        {
            FOUND,
            NOT_FOUND,
            INVALID_ARGUMENT
        };

        TransactionValidatorState fillOutputsSpentByBlock(uint32_t blockIndex) const;

        Crypto::Hash pushBlockToAnotherCache(IBlockchainCache &segment, PushedBlockInfo &&pushedBlockInfo);

        void requestDeleteSpentOutputs(
            BlockchainWriteBatch &writeBatch,
            uint32_t splitBlockIndex,
            const TransactionValidatorState &spentOutputs);

        std::vector<Crypto::Hash> requestTransactionHashesFromBlockIndex(uint32_t splitBlockIndex);

        void requestDeleteTransactions(
            BlockchainWriteBatch &writeBatch,
            const std::vector<Crypto::Hash> &transactionHashes);

        void requestDeletePaymentIds(
            BlockchainWriteBatch &writeBatch,
            const std::vector<Crypto::Hash> &transactionHashes);

        void requestDeletePaymentId(BlockchainWriteBatch &writeBatch, const Crypto::Hash &paymentId, size_t toDelete);

        void requestDeleteKeyOutputs(
            BlockchainWriteBatch &writeBatch,
            const std::map<IBlockchainCache::Amount, IBlockchainCache::GlobalOutputIndex> &boundaries);

        void requestDeleteKeyOutputsAmount(
            BlockchainWriteBatch &writeBatch,
            IBlockchainCache::Amount amount,
            IBlockchainCache::GlobalOutputIndex boundary,
            uint32_t outputsCount);

        void requestRemoveTimestamp(BlockchainWriteBatch &batch, uint64_t timestamp, const Crypto::Hash &blockHash);

        uint8_t getBlockMajorVersionForHeight(uint32_t height) const;

        uint64_t getCachedTransactionsCount() const;

        std::vector<CachedBlockInfo> getLastCachedUnits(uint32_t blockIndex, size_t count, UseGenesis useGenesis) const;

        std::vector<CachedBlockInfo> getLastDbUnits(uint32_t blockIndex, size_t count, UseGenesis useGenesis) const;
    };
} // namespace CryptoNote
