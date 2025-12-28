#include <iostream>
#include <chrono>
#include <thread>
#include <string>
#include <map>
#include <variant>
#include <functional>
#include <algorithm>
#include <cstdlib> // Required for std::system()

// This is actually one piece that belongs to a block
struct ActiveBlock
{
};

struct StaticBlock
{
};

using BlockPiece = std::variant<StaticBlock, ActiveBlock>;
using BlockPtr = std::shared_ptr<BlockPiece>;
using Grid = std::vector<std::vector<BlockPtr>>;


void ForEachInGrid(Grid& grid, std::function<void(BlockPtr&)> func)
{
    for (auto& row : grid)
    {
        for (auto& block : row)
        {
            func(block);
        }
    }
}

void ExplodeFullRows(Grid& grid)
{
    for (auto& row : grid)
    {
        if (std::ranges::all_of(row, [](const auto& blockPiece)
        {
            return blockPiece.get() != nullptr;
        }))
        {
            std::ranges::for_each(row, [](auto& blockPiece)
            {
                blockPiece.reset();
            });
        }
    }
}

struct BlockXYOffsets
{
    explicit BlockXYOffsets(std::vector<std::pair<size_t, size_t>> xyOffsets)
    : mXYOffsets(std::move(xyOffsets))
    {  
        if (mXYOffsets.size() != 4)
        {
            throw std::runtime_error("Cannot have a block without 4 pieces!");
        }
    }

    std::vector<std::pair<size_t, size_t>> mXYOffsets;
};

const BlockXYOffsets RandomlySelectOrientation()
{
    const std::vector<BlockXYOffsets> xyOffsetOfNewBlock = 
    {
        // Long boy
        BlockXYOffsets({{0, 0}, {0, 1}, {0, 2}, {0, 3}}),
        // Z
        BlockXYOffsets({{0, 0}, {0, 1}, {1, 1}, {1, 2}}),
        // other way Z
        BlockXYOffsets({{1, 0}, {1, 1}, {0, 1}, {0, 2}}),
        // squawe
        BlockXYOffsets({{0, 0}, {1, 0}, {1, 1}, {0, 1}}),
        // L
        BlockXYOffsets({{0, 0}, {1, 0}, {1, 1}, {1, 2}}),
        // other way L
        BlockXYOffsets({{0, 0}, {1, 0}, {0, 1}, {0, 2}}),
    };

    size_t randomBlockIndex = static_cast<size_t>(static_cast<size_t>(std::rand()) % xyOffsetOfNewBlock.size());
    return xyOffsetOfNewBlock[randomBlockIndex];
}

enum class Orientation : int
{
    ZERO = 0,
    NINETY = 1,
    ONE_EIGHTY = 2,
    TWO_SEVENTY = 3,
};

class CurrentBlock
{
public:

    CurrentBlock(Grid& grid)
    : mGrid(grid)
    , mBlockXYOffsets(RandomlySelectOrientation())
    {        
        Reset();
    }

    void MoveDownAndMaybeRemakeBlockAtStart()
    {
        if (!DrawInNewPlaceIfPossible(mXStart + 1, mYStart, mOrientation))
        {
            // If we couldn't move it down, replace it with inactive blocks and restart
            TraverseLayout([](Grid& grid, size_t x, size_t y)
            {
                grid[x][y] = std::make_shared<BlockPiece>(StaticBlock());
            });
            Reset();
        }
    }

    bool TranslateLeft()
    {
        return DrawInNewPlaceIfPossible(mXStart, mYStart - 1, mOrientation);
    }

    bool TranslateRight()
    {
        return DrawInNewPlaceIfPossible(mXStart, mYStart + 1, mOrientation);
    }

    bool RotateRight()
    {
        auto newOrientation = static_cast<Orientation>((static_cast<int>(mOrientation) + 1) % 4);

        std::cout << "Rotating right: " << static_cast<int>(newOrientation) << std::flush;
            
        return DrawInNewPlaceIfPossible(mXStart, mYStart, newOrientation);
    }

    bool RotateLeft()
    {
        int newOrientationInt = static_cast<int>(mOrientation) - 1;
        if (newOrientationInt < 0) 
        {
            newOrientationInt = 3;
        }
        auto newOrientation = static_cast<Orientation>(newOrientationInt);

        std::cout << "Rotating left: " << static_cast<int>(newOrientation) << std::flush;
            
        return DrawInNewPlaceIfPossible(mXStart, mYStart, newOrientation);
    }

private:
    void Reset()
    {
        mBlockXYOffsets = RandomlySelectOrientation();
        mOrientation = Orientation::ZERO;
        mXStart = 0;
        mYStart = mGrid.back().size() / 2;


        if (!DrawInNewPlaceIfPossible(mXStart, mYStart, mOrientation))
        {
            throw std::runtime_error("GAME OVER");
        }
    }

    // Returns if the block can be drawn in this position
    bool DrawInNewPlaceIfPossible(size_t newX, size_t newY, Orientation newOrientation)
    {
        bool canWriteAll = true;
        TraverseLayout([&canWriteAll](const Grid& grid, size_t x, size_t y)
        {
            if (x >= grid.size() || y >= grid[x].size() || x < 0 || y < 0)
            {
                canWriteAll = false;
                return;
            }

            if (grid[x][y] != nullptr && std::holds_alternative<StaticBlock>(*grid[x][y]))
            {
                canWriteAll = false;
            }
        }, std::make_pair(newX, newY), newOrientation);

        if (canWriteAll)
        {
            // Erase existing blocks
            TraverseLayout([](Grid& grid, size_t x, size_t y)
            {
                grid[x][y].reset();
            });   

            // Now write new blocks and update coords
            mXStart = newX;
            mYStart = newY;
            mOrientation = newOrientation;
            TraverseLayout([](Grid& grid, size_t x, size_t y)
            {
                grid[x][y] = std::make_shared<BlockPiece>(ActiveBlock());
            });   

            return true;
        }

        return false;
    }

    void TraverseLayout(std::function<void(Grid&, size_t, size_t)> func, 
                        std::optional<std::pair<size_t, size_t>> xyOverrides = std::nullopt, 
                        std::optional<Orientation> orientationOverride = std::nullopt) 
    {
        const size_t xStart = xyOverrides.value_or(std::make_pair(mXStart, mYStart)).first;
        const size_t yStart = xyOverrides.value_or(std::make_pair(mXStart, mYStart)).second;

        for (const auto& [xOffset, yOffset] : mBlockXYOffsets.mXYOffsets)
        {
            switch (orientationOverride.value_or(mOrientation))
            {
                case Orientation::ZERO:
                    func(mGrid, xStart + xOffset, yStart + yOffset);
                    break;
                case Orientation::NINETY:
                    func(mGrid, xStart + yOffset, yStart - xOffset);
                    break;
                case Orientation::ONE_EIGHTY:
                    func(mGrid, xStart - yOffset, yStart - xOffset);
                    break;
                case Orientation::TWO_SEVENTY:
                    func(mGrid, xStart - yOffset, yStart + xOffset);
                    break;
            }
        }
    }

    Grid& mGrid;
    BlockXYOffsets mBlockXYOffsets;
    Orientation mOrientation = Orientation::ZERO;
    size_t mXStart;
    size_t mYStart;
};

void Tick(Grid& grid, CurrentBlock& currentBlock)
{
    currentBlock.MoveDownAndMaybeRemakeBlockAtStart();
    ExplodeFullRows(grid);
}

enum class NextInput
{
    ROTATE_LEFT,
    ROTATE_RIGHT,
    TRANSLATE_LEFT,
    TRANSLATE_RIGHT,
    DO_NOTHING
};

// Input things
class InputThread
{
public:
    InputThread()
    : mThread([this]{ TakeInputForever(); })
    {
    }

    NextInput GetAndResetInput()
    {
        std::cout << "Getting input" <<std::endl;
        auto ret = std::exchange(mNextInput, NextInput::DO_NOTHING);
        std::cout << "Got input" << std::flush;
        return ret;
    }

private:

    void TakeInputForever()
    {
        while (true)
        {
            char inputChar;
            std::cin >> inputChar;

            // Can ONLY be l or r
            if (inputChar == 's')
            {
                std::cout << "ROTATE LEFT";
                mNextInput = NextInput::ROTATE_LEFT;
            }
            else if (inputChar == 'w')
            {
                std::cout << "ROTATE RIGHT";
                mNextInput = NextInput::ROTATE_RIGHT;
            }
            if (inputChar == 'a')
            {
                std::cout << "TRANSLATE LEFT";
                mNextInput = NextInput::TRANSLATE_LEFT;
            }
            else if (inputChar == 'd')
            {
                std::cout << "TRANSLATE RIGHT";
                mNextInput = NextInput::TRANSLATE_RIGHT;
            }
            else
            {
                std::cout << "UNKNOWN INPUT: " << inputChar;
            }
        }
    }    

    NextInput mNextInput = NextInput::DO_NOTHING;
    std::jthread mThread;
};


void ApplyInputToCurrentBlock(InputThread& inputThread, CurrentBlock& currentBlock)
{
    switch (inputThread.GetAndResetInput())
    {
        case NextInput::ROTATE_LEFT:
            currentBlock.RotateLeft();
            break;
        case NextInput::ROTATE_RIGHT:
            currentBlock.RotateRight();
            break;
        case NextInput::TRANSLATE_LEFT:
            currentBlock.TranslateLeft();
            break;
        case NextInput::TRANSLATE_RIGHT:
            currentBlock.TranslateRight();
            break;
        default:
            break;
    }
}


void PrintGridToOutut(const Grid& grid)
{
    for (const auto& row : grid)
    {
        std::cout << "|";
        for (const auto& block : row)
        {
            if (block.get() != nullptr)
            {
                if (std::holds_alternative<StaticBlock>(*block))
                {
                    std::cout << " + ";
                }
                else 
                {
                    std::cout << " * ";
                }
            }
            else
            {
                std::cout << "   ";
            }
        }
        std::cout << "|" << std::endl;
    }

    std::cout << "__";
    for (const auto& _ : grid.back())
    {
        std::cout << "___";
    }
    std::cout << std::flush;
}


constexpr size_t GRID_X_DIMENSION = 10;
constexpr size_t GRID_Y_DIMENSION = 40;
const std::string RESET_TERMINAL = "\033[2J\033[1;1H";


int main() 
{
    InputThread inputThread;

    Grid grid = Grid(GRID_Y_DIMENSION, std::vector<BlockPtr>(GRID_X_DIMENSION));
    CurrentBlock currentBlock(grid);

    while (true)
    {
        PrintGridToOutut(grid);
        ApplyInputToCurrentBlock(inputThread, currentBlock);
        Tick(grid, currentBlock);

        // Wait a bit to simulate work
        std::this_thread::sleep_for(std::chrono::milliseconds(200));

        std::cout << RESET_TERMINAL;
    }
    // Output a final newline character to move to the next line after the updates are done
    std::cout << std::endl; 

    return 0;
}

