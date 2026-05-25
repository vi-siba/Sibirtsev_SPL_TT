#include <iostream>
#include <random>
#include <iomanip>
#include <algorithm>
#include <stdexcept>

// Hybrid pseudo-random loot distribution system.
//
// Features:
// - Progressive chance increase after failed attempts (soft pity)
// - Temporary chance reduction after successful rare drops
// - Consecutive rare drop protection
//
// Goal:
// Reduce extreme random streaks while preserving perceived randomness for the player.

class LootSystem {
private:
    int RarePityN;
    float BaseRareChance;
    float FailureAccumulator;
    float SuccessPenalty;
    int MaxConsecutiveRares;

    int ConsecutiveRareCount;
    int TotalRareDrops;

    std::mt19937 RNG;
    std::uniform_real_distribution<float> RandomDistribution;

public:
    LootSystem(int rarePityN, int maxConsecutiveRares)
        : RarePityN(rarePityN),
        BaseRareChance(1.0f / rarePityN),
        FailureAccumulator(0.0f),
        SuccessPenalty(BaseRareChance * 0.5f),
        MaxConsecutiveRares(maxConsecutiveRares),
        ConsecutiveRareCount(0),
        TotalRareDrops(0),
        RNG(std::random_device{}()),
        RandomDistribution(0.0f, 1.0f) {
        validateParameters();
    }

    bool openChest() {
        // Guaranteed drop of a common item when the limit is reached
        if (ConsecutiveRareCount >= MaxConsecutiveRares) {
            ConsecutiveRareCount = 0;
            FailureAccumulator += BaseRareChance;
            return false;
        }

        // Chance increases with each failed attempt
        float chanceToRoll = std::clamp(BaseRareChance + FailureAccumulator, 0.01f, 1.0f);
        bool isRare = RandomDistribution(RNG) < chanceToRoll;

        if (isRare) {
            // Rare item dropped: increase streak and apply success penalty
            TotalRareDrops++;
            ConsecutiveRareCount++;
            FailureAccumulator = -SuccessPenalty;
        }
        else {
            // No rare drop: reset rare streak and increase pity bonus
            ConsecutiveRareCount = 0;
            FailureAccumulator += BaseRareChance;
            FailureAccumulator = std::min(FailureAccumulator, 1.0f);
        }

        return isRare;
    }

    int getTotalRareDrops() const { return TotalRareDrops; }

private:
    void validateParameters() const {
        if (RarePityN <= 0)
            throw std::invalid_argument("RarePityN must be positive");
        if (MaxConsecutiveRares <= 0)
            throw std::invalid_argument("MaxConsecutiveRares must be positive");
    }
};

int main() {
    int rarePityN, maxConsecutiveRares, testAttempts;

    std::cout << "Enter N for 1/N base rare chance: ";
    std::cin >> rarePityN;
    std::cout << "Enter max consecutive rares allowed: ";
    std::cin >> maxConsecutiveRares;
    std::cout << "Enter test attempts: ";
    std::cin >> testAttempts;


    try {
        if (testAttempts <= 0)
            throw std::invalid_argument("Test attempts must be positive");
        
        LootSystem system(rarePityN, maxConsecutiveRares);

        for (int i = 0; i < testAttempts; ++i) {
            system.openChest();
        }

        float actualChance = (static_cast<float>(system.getTotalRareDrops()) / testAttempts) * 100;
        float expectedChance = (1.0f / rarePityN) * 100;

        std::cout << "\n--- Results ---\n";
        std::cout << std::fixed << std::setprecision(2);
        std::cout << "Total rares: " << system.getTotalRareDrops() << "/" << testAttempts << std::endl;
        std::cout << "Expected rate: " << expectedChance << "%" << std::endl;
        std::cout << "Actual rate: " << actualChance << "%" << std::endl;

    }
    catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}