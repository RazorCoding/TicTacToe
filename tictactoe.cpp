// ============================================================================
// Tic-Tac-Toe — Expert C++ Implementation
// ============================================================================
//
// This file is a complete, "expert level" Tic-Tac-Toe game written in C++.
// It is heavily commented so that even a child (or a beginner programmer)
// can follow along and understand what each part does.
//
// What the game can do:
//   * Play Human vs Human, Human vs AI, or AI vs AI.
//   * AI difficulty: Easy / Medium / Hard / Impossible (unbeatable).
//   * Undo and Redo moves.
//   * Keep a scoreboard across games.
//   * Replay games.
//
// The AI uses a famous algorithm called "Minimax" with "Alpha-Beta pruning"
// to look ahead and pick the best move. (See the AI class below.)
//
// How to build (compile) this file:
//   g++ -std=c++20 -O2 -Wall -Wextra -Wpedantic tictactoe.cpp -o tictactoe
// Then run it with:  ./tictactoe
// ============================================================================

// ---------------------------------------------------------------------------
// #include lines bring in "libraries" — ready-made tools we can use.
// Think of them like borrowing toy boxes from a big toy library.
// ---------------------------------------------------------------------------
#include <algorithm>   // std::all_of, std::max, std::min, std::shuffle
#include <array>       // std::array (a fixed-size list)
#include <chrono>      // for measuring time (used to seed randomness)
#include <cstdint>     // fixed-size integers like std::uint64_t
#include <iostream>    // printing to screen / reading from keyboard
#include <limits>      // biggest/smallest numbers (std::numeric_limits)
#include <map>         // std::map (a dictionary: name -> number)
#include <memory>      // std::unique_ptr (smart pointers that clean up themselves)
#include <optional>    // std::optional (a value that might not exist)
#include <random>      // random number generators
#include <sstream>     // string streams (not heavily used here)
#include <string>      // std::string (text)
#include <vector>      // std::vector (a list that can grow)

// Everything in this program lives inside the "ttt" namespace.
// A namespace is like a folder: it keeps our names from clashing
// with names in other code.
namespace ttt {

// ----------------------------------------------------------------------------
// ANSI color helpers
// ----------------------------------------------------------------------------
// These are special text codes that make the terminal print in colors.
// "\033[31m" means "switch to red", "\033[0m" means "back to normal".
namespace color {
inline const char* reset   = "\033[0m";   // back to default color
inline const char* bold    = "\033[1m";   // make text bold
inline const char* dim     = "\033[2m";   // make text dim/faint
inline const char* red     = "\033[31m";  // red (used for X)
inline const char* green   = "\033[32m";  // green
inline const char* yellow  = "\033[33m";  // yellow
inline const char* blue    = "\033[34m";  // blue (used for O)
inline const char* magenta = "\033[35m";  // magenta
inline const char* cyan    = "\033[36m";  // cyan
inline const char* white   = "\033[37m";  // white
} // namespace color

// ----------------------------------------------------------------------------
// Types (basic building blocks)
// ----------------------------------------------------------------------------
// Mark = what is written in a cell: Empty, X, or O.
enum class Mark : char { Empty = ' ', X = 'X', O = 'O' };

// Difficulty = how smart the AI is.
enum class Difficulty { Easy, Medium, Hard, Impossible };

// GameMode = who is playing.
enum class GameMode { PvP, PvAI, AiVsAi };

// Turn a Mark into a single character we can print.
inline char markChar(Mark m) {
    switch (m) {
        case Mark::X: return 'X';
        case Mark::O: return 'O';
        default:      return ' ';   // empty cell shows a space
    }
}

// Give the other player's mark: X's opponent is O, O's opponent is X.
inline Mark opponent(Mark m) { return (m == Mark::X) ? Mark::O : Mark::X; }

// ----------------------------------------------------------------------------
// Board: the 3x3 grid
// ----------------------------------------------------------------------------
// The Board remembers:
//   - which cell has which mark (cells_)
//   - the order moves were made (history_)  -> used for Undo
//   - moves that were undone (redo_)         -> used for Redo
class Board {
public:
    // The board is 3 rows by 3 columns = 9 cells.
    static constexpr int SIZE = 3;          // 3 rows and 3 columns
    static constexpr int CELLS = SIZE * SIZE; // 9 cells total

    // Constructor: when a Board is created, start empty.
    Board() { reset(); }

    // Make the board empty again (clear everything).
    void reset() {
        cells_.fill(Mark::Empty);   // all 9 cells become Empty
        history_.clear();           // forget move order
        redo_.clear();              // forget undone moves
    }

    // Is every cell filled? (used to detect a draw)
    bool isFull() const {
        return std::all_of(cells_.begin(), cells_.end(),
                           [](Mark m){ return m != Mark::Empty; });
    }

    // Is this cell empty? (idx must be 0..8)
    bool isEmpty(int idx) const {
        return idx >= 0 && idx < CELLS && cells_[idx] == Mark::Empty;
    }

    // Read a cell by index (0..8) or by row/column.
    Mark at(int idx) const { return cells_.at(idx); }
    Mark at(int r, int c) const { return cells_.at(r * SIZE + c); }

    // Place a mark in a cell. Returns false if the cell is taken/invalid.
    // Also records the move in history_ and clears the redo list.
    bool place(int idx, Mark m) {
        if (!isEmpty(idx)) return false;   // can't place on taken cell
        cells_[idx] = m;                   // write the mark
        history_.push_back(idx);           // remember this move
        redo_.clear();                     // new move cancels redo history
        return true;
    }

    // Undo the last move. Returns which cell & mark were undone (if any).
    std::optional<std::pair<int, Mark>> undo() {
        if (history_.empty()) return std::nullopt;   // nothing to undo
        int idx = history_.back();                  // last moved cell
        Mark m = cells_[idx];                       // its mark
        cells_[idx] = Mark::Empty;                  // empty it
        history_.pop_back();                        // remove from history
        redo_.push_back(idx);                       // remember for redo
        return std::make_pair(idx, m);
    }

    // Redo the last undone move. Returns true if it worked.
    bool redo() {
        if (redo_.empty()) return false;
        int idx = redo_.back();                    // cell to redo
        redo_.pop_back();
        // Figure out whose turn it was: even move count -> X, odd -> O
        Mark m = (history_.size() % 2 == 0) ? Mark::X : Mark::O;
        cells_[idx] = m;                           // place mark back
        history_.push_back(idx);                   // record in history
        return true;
    }

    // Check if someone won. Returns the winning mark, or Empty if no win yet.
    Mark winner() const {
        // All 8 winning lines: 3 rows, 3 cols, 2 diagonals.
        static const int lines[8][3] = {
            {0,1,2},{3,4,5},{6,7,8}, // rows
            {0,3,6},{1,4,7},{2,5,8}, // columns
            {0,4,8},{2,4,6}          // diagonals
        };
        for (auto& L : lines) {
            Mark a = cells_[L[0]], b = cells_[L[1]], c = cells_[L[2]];
            // All three same and not empty -> that player wins!
            if (a != Mark::Empty && a == b && b == c) return a;
        }
        return Mark::Empty;   // no winner yet
    }

    // Is the game over? (someone won OR board is full)
    bool isTerminal() const {
        return winner() != Mark::Empty || isFull();
    }

    // How many moves have been played?
    const std::vector<int>& history() const { return history_; }
    int moveCount() const { return static_cast<int>(history_.size()); }

    // Score for a finished board, from the view of `forMark`.
    // +10 if forMark won, -10 if opponent won, 0 otherwise.
    int score(Mark forMark) const {
        Mark w = winner();
        if (w == forMark) return 10;
        if (w == opponent(forMark)) return -10;
        return 0;
    }

    // Print the board on screen. cursor highlights a cell; showNumbers shows 1-9.
    void print(int cursor = -1, bool showNumbers = false) const {
        using namespace color;
        std::cout << "\n";
        for (int r = 0; r < SIZE; ++r) {          // each row
            std::cout << "  ";
            for (int c = 0; c < SIZE; ++c) {      // each column
                int idx = r * SIZE + c;           // cell number 0..8
                Mark m = cells_[idx];
                if (idx == cursor) {
                    // highlighted cell (used for cursor, rarely here)
                    std::cout << bold << cyan << "["
                              << (showNumbers ? std::to_string(idx+1)
                                              : std::string(1, markChar(m)))
                              << "]" << color::reset;
                } else {
                    char ch = markChar(m);
                    if (ch == 'X')      std::cout << bold << red   << " " << ch << " " << color::reset;
                    else if (ch == 'O') std::cout << bold << blue  << " " << ch << " " << color::reset;
                    else                std::cout << dim   << " " << (showNumbers ? std::to_string(idx+1) : " ") << " " << color::reset;
                }
                if (c < SIZE - 1) std::cout << dim << "|" << color::reset;  // column separator
            }
            std::cout << "\n";
            if (r < SIZE - 1) std::cout << "  " << dim << "---+---+---" << color::reset << "\n"; // row separator
        }
        std::cout << "\n";
    }

private:
    std::array<Mark, CELLS> cells_{};   // the 9 cells
    std::vector<int> history_;           // order of played moves
    std::vector<int> redo_;              // undone moves (for redo)
};

// ----------------------------------------------------------------------------
// AI: the computer player's brain
// ----------------------------------------------------------------------------
// The AI uses "Minimax": it imagines every possible future move,
// scores the final outcome, and picks the move that leads to the best
// result. "Alpha-Beta pruning" skips branches that can't change the answer,
// making it much faster.
class AI {
public:
    // difficulty: how smart; mark: X or O for this AI; seed: random seed (0 = auto)
    explicit AI(Difficulty d = Difficulty::Impossible, Mark mark = Mark::X,
                std::uint64_t seed = 0)
        : difficulty_(d), mark_(mark) {
        // If no seed given, use current time so games vary.
        rng_.seed(seed ? seed : static_cast<std::uint64_t>(
            std::chrono::high_resolution_clock::now().time_since_epoch().count()));
    }

    void setMark(Mark m) { mark_ = m; }
    Mark mark() const { return mark_; }

    // Decide which cell (0..8) to play, or -1 if no move.
    int chooseMove(const Board& board) {
        if (board.isTerminal()) return -1;   // game already over

        // Easy: just pick a random legal move.
        if (difficulty_ == Difficulty::Easy) {
            return randomMove(board);
        }
        // Medium: 40% random (to be beatable), otherwise think 2 moves ahead.
        if (difficulty_ == Difficulty::Medium) {
            if (dist_(rng_) < 0.40) return randomMove(board);
            return minimaxMove(board, 2);
        }
        // Hard: think 4 moves ahead.
        if (difficulty_ == Difficulty::Hard) {
            return minimaxMove(board, 4);
        }
        // Impossible: think all the way to the end (unbeatable).
        return minimaxMove(board, 9);
    }

private:
    // Pick a random empty cell.
    int randomMove(const Board& board) {
        std::vector<int> legal;
        for (int i = 0; i < Board::CELLS; ++i)
            if (board.isEmpty(i)) legal.push_back(i);
        if (legal.empty()) return -1;
        std::uniform_int_distribution<std::size_t> d(0, legal.size() - 1);
        return legal[d(rng_)];
    }

    // Try every legal first move, score each with minimax, keep the best.
    int minimaxMove(const Board& board, int maxDepth) {
        int bestScore = std::numeric_limits<int>::min();  // start very low
        int bestMove = -1;
        // Shuffle order so ties break randomly (more fun).
        std::vector<int> order = {0,1,2,3,4,5,6,7,8};
        std::shuffle(order.begin(), order.end(), rng_);

        for (int idx : order) {
            if (!board.isEmpty(idx)) continue;   // skip taken cells
            Board copy = board;
            copy.place(idx, mark_);              // try this move
            // Score the resulting position (opponent's turn next).
            int score = minimax(copy, 0, false, mark_, maxDepth,
                                std::numeric_limits<int>::min(),
                                std::numeric_limits<int>::max());
            if (score > bestScore) {             // better than best so far?
                bestScore = score;
                bestMove = idx;
            }
        }
        return bestMove;
    }

    // The recursive minimax search.
    // board: current position; depth: how deep we are;
    // isMaximizing: true = AI's turn (maximize score), false = opponent (minimize);
    // aiMark: which mark the AI plays; maxDepth: depth limit;
    // alpha/beta: pruning bounds.
    int minimax(Board board, int depth, bool isMaximizing, Mark aiMark,
                int maxDepth, int alpha, int beta) {
        // If someone already won, score it (prefer fast wins / slow losses).
        Mark w = board.winner();
        if (w != Mark::Empty) {
            int base = (w == aiMark) ? 10 : -10;
            return base - depth;
        }
        if (board.isFull()) return 0;        // draw
        if (depth >= maxDepth) return 0;     // depth limit reached

        Mark current = isMaximizing ? aiMark : opponent(aiMark);

        if (isMaximizing) {
            int best = std::numeric_limits<int>::min();
            for (int i = 0; i < Board::CELLS; ++i) {
                if (!board.isEmpty(i)) continue;
                Board next = board;
                next.place(i, current);
                best = std::max(best, minimax(next, depth + 1, false, aiMark,
                                             maxDepth, alpha, beta));
                alpha = std::max(alpha, best);
                if (beta <= alpha) break;     // prune: opponent won't allow this
            }
            return best;
        } else {
            int best = std::numeric_limits<int>::max();
            for (int i = 0; i < Board::CELLS; ++i) {
                if (!board.isEmpty(i)) continue;
                Board next = board;
                next.place(i, current);
                best = std::min(best, minimax(next, depth + 1, true, aiMark,
                                             maxDepth, alpha, beta));
                beta = std::min(beta, best);
                if (beta <= alpha) break;     // prune: AI won't allow this
            }
            return best;
        }
    }

    Difficulty difficulty_;
    Mark mark_;
    std::mt19937_64 rng_;                      // random number engine
    std::uniform_real_distribution<double> dist_{0.0, 1.0};
};

// ----------------------------------------------------------------------------
// Player: a common interface for human and AI players
// ----------------------------------------------------------------------------
// "abstract base class": defines what every player must be able to do.
class Player {
public:
    virtual ~Player() = default;              // virtual destructor (good practice)
    virtual std::string name() const = 0;     // player's name
    virtual Mark mark() const = 0;             // X or O
    virtual bool isHuman() const = 0;         // human or computer?
    // Ask for a move. Returns cell index or -1. May set `special` to a command.
    virtual int getMove(const Board& board, std::string& special) = 0;
};

// A human player: asks the keyboard for input.
class HumanPlayer : public Player {
public:
    HumanPlayer(std::string name, Mark m) : name_(std::move(name)), mark_(m) {}
    std::string name() const override { return name_; }
    Mark mark() const override { return mark_; }
    bool isHuman() const override { return true; }

    int getMove(const Board& board, std::string& special) override {
        special.clear();
        while (true) {
            // Ask the user for a move.
            std::cout << color::bold << name_ << color::reset
                      << " (" << color::bold << (mark_ == Mark::X ? color::red : color::blue)
                      << markChar(mark_) << color::reset << ") move [1-9, u=undo, r=redo, q=quit]: ";
            std::string line;
            if (!std::getline(std::cin, line)) { special = "quit"; return -1; }  // EOF -> quit

            // Trim leading/trailing spaces.
            auto trim = [](std::string& s){
                while(!s.empty() && std::isspace((unsigned char)s.front())) s.erase(s.begin());
                while(!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back();
            };
            trim(line);
            if (line.empty()) continue;   // ignore blank input

            // Special commands:
            if (line == "q" || line == "quit") { special = "quit"; return -1; }
            if (line == "u" || line == "undo") { special = "undo"; return -1; }
            if (line == "r" || line == "redo") { special = "redo"; return -1; }
            if (line == "h" || line == "help") { special = "help"; return -1; }

            // Otherwise expect a number 1..9.
            try {
                int v = std::stoi(line);
                if (v < 1 || v > 9) {
                    std::cout << color::red << "  Out of range. Use 1-9.\n" << color::reset;
                    continue;
                }
                int idx = v - 1;   // convert 1..9 to 0..8
                if (!board.isEmpty(idx)) {
                    std::cout << color::red << "  Cell occupied. Choose another.\n" << color::reset;
                    continue;
                }
                return idx;        // valid move
            } catch (...) {
                std::cout << color::red << "  Invalid input.\n" << color::reset;
            }
        }
    }

private:
    std::string name_;
    Mark mark_;
};

// An AI player: wraps an AI brain.
class AIPlayer : public Player {
public:
    AIPlayer(std::string name, Mark m, Difficulty d)
        : name_(std::move(name)), mark_(m), ai_(d, m) {}
    std::string name() const override { return name_; }
    Mark mark() const override { return mark_; }
    bool isHuman() const override { return false; }

    int getMove(const Board& board, std::string& special) override {
        special.clear();
        // Show "thinking..." then erase it.
        std::cout << color::dim << "  " << name_ << " is thinking..." << color::reset << std::flush;
        int mv = ai_.chooseMove(board);
        std::cout << "\r" << std::string(40, ' ') << "\r";
        return mv;
    }

private:
    std::string name_;
    Mark mark_;
    AI ai_;
};

// ----------------------------------------------------------------------------
// Scoreboard: remembers wins/draws across games
// ----------------------------------------------------------------------------
struct Scoreboard {
    std::map<std::string, int> wins;   // name -> number of wins
    int draws = 0;
    int games = 0;
    void recordWin(const std::string& name) { wins[name]++; games++; }
    void recordDraw() { draws++; games++; }
    void print() const {
        std::cout << color::bold << "\n=== Scoreboard ===\n" << color::reset;
        for (auto& [n, w] : wins)
            std::cout << "  " << n << ": " << w << " wins\n";
        std::cout << "  Draws: " << draws << "   Total games: " << games << "\n";
    }
};

// ----------------------------------------------------------------------------
// Game: ties everything together (menus, play loop)
// ----------------------------------------------------------------------------
class Game {
public:
    Game() = default;

    void run() {
        printBanner();
        bool running = true;
        while (running) {
            mainMenu(running);   // show menu until user quits
        }
        std::cout << color::cyan << "\nThanks for playing! Goodbye.\n" << color::reset;
    }

private:
    void printBanner() {
        std::cout << color::bold << color::magenta
                  << "\n╔══════════════════════════════════════╗\n"
                  << "║       TIC-TAC-TOE  (Expert C++)      ║\n"
                  << "║   Minimax AI · Undo/Redo · Scores    ║\n"
                  << "╚══════════════════════════════════════╝\n"
                  << color::reset;
    }

    void mainMenu(bool& running) {
        std::cout << color::bold << "\nMain Menu\n" << color::reset;
        std::cout << "  1) Player vs Player\n";
        std::cout << "  2) Player vs AI\n";
        std::cout << "  3) AI vs AI\n";
        std::cout << "  4) View scoreboard\n";
        std::cout << "  5) Quit\n";
        std::cout << "Choice: ";
        std::string line;
        if (!std::getline(std::cin, line)) { running = false; return; }  // EOF
        if (line == "1") play(GameMode::PvP);
        else if (line == "2") play(GameMode::PvAI);
        else if (line == "3") play(GameMode::AiVsAi);
        else if (line == "4") scoreboard_.print();
        else if (line == "5") running = false;
        else std::cout << color::red << "Invalid choice.\n" << color::reset;
    }

    Difficulty chooseDifficulty() {
        std::cout << "Difficulty: 1)Easy 2)Medium 3)Hard 4)Impossible: ";
        std::string line;
        std::getline(std::cin, line);
        if (line == "1") return Difficulty::Easy;
        if (line == "2") return Difficulty::Medium;
        if (line == "3") return Difficulty::Hard;
        return Difficulty::Impossible;   // default to hardest
    }

    // Create the two players based on the chosen mode.
    std::pair<std::unique_ptr<Player>, std::unique_ptr<Player>>
    buildPlayers(GameMode mode) {
        std::unique_ptr<Player> p1, p2;
        if (mode == GameMode::PvP) {
            std::cout << "Player 1 (X) name: ";
            std::string n1; std::getline(std::cin, n1);
            if (n1.empty()) n1 = "Player1";
            std::cout << "Player 2 (O) name: ";
            std::string n2; std::getline(std::cin, n2);
            if (n2.empty()) n2 = "Player2";
            p1 = std::make_unique<HumanPlayer>(n1, Mark::X);
            p2 = std::make_unique<HumanPlayer>(n2, Mark::O);
        } else if (mode == GameMode::PvAI) {
            std::cout << "Your name: ";
            std::string n; std::getline(std::cin, n);
            if (n.empty()) n = "Human";
            Difficulty d = chooseDifficulty();
            std::cout << "Play as X (first)? (y/n): ";
            std::string c; std::getline(std::cin, c);
            bool asX = (c.empty() || c[0] == 'y' || c[0] == 'Y');
            if (asX) {
                p1 = std::make_unique<HumanPlayer>(n, Mark::X);
                p2 = std::make_unique<AIPlayer>("AI", Mark::O, d);
            } else {
                p1 = std::make_unique<AIPlayer>("AI", Mark::X, d);
                p2 = std::make_unique<HumanPlayer>(n, Mark::O);
            }
        } else {   // AiVsAi
            Difficulty d1 = chooseDifficulty();
            std::cout << "AI-1 difficulty set. AI-2 difficulty: ";
            Difficulty d2 = chooseDifficulty();
            p1 = std::make_unique<AIPlayer>("AI-1", Mark::X, d1);
            p2 = std::make_unique<AIPlayer>("AI-2", Mark::O, d2);
        }
        return {std::move(p1), std::move(p2)};
    }

    // Play one or more games with the chosen players.
    void play(GameMode mode) {
        auto [p1, p2] = buildPlayers(mode);
        bool quit = false;
        while (!quit) {
            Board board;
            bool gameDone = false;
            while (!quit && !gameDone) {
                board.print();                       // show board
                Mark w = board.winner();
                if (w != Mark::Empty) {              // someone won
                    announceWin(w == p1->mark() ? p1->name() : p2->name());
                    scoreboard_.recordWin(w == p1->mark() ? p1->name() : p2->name());
                    gameDone = true;
                    break;
                }
                if (board.isFull()) {                // draw
                    std::cout << color::yellow << "  It's a draw!\n" << color::reset;
                    scoreboard_.recordDraw();
                    gameDone = true;
                    break;
                }

                // Whose turn? Even move count -> player 1 (X), else player 2 (O).
                Player* cur = (board.moveCount() % 2 == 0) ? p1.get() : p2.get();
                std::string special;
                int mv = cur->getMove(board, special);

                // Handle special commands:
                if (special == "quit") { quit = true; continue; }
                if (special == "undo") {
                    if (board.undo()) std::cout << color::dim << "  Undone.\n" << color::reset;
                    else std::cout << color::red << "  Nothing to undo.\n" << color::reset;
                    continue;
                }
                if (special == "redo") {
                    if (board.redo()) std::cout << color::dim << "  Redone.\n" << color::reset;
                    else std::cout << color::red << "  Nothing to redo.\n" << color::reset;
                    continue;
                }
                if (special == "help") { printHelp(); continue; }

                if (mv < 0) { std::cout << color::red << "  No move.\n" << color::reset; continue; }
                board.place(mv, cur->mark());   // make the move
            }

            if (quit) break;
            board.print();
            std::cout << "\nPlay again? (y/n): ";
            std::string c; std::getline(std::cin, c);
            if (!(c.empty() || c[0] == 'y' || c[0] == 'Y')) quit = true;
        }
    }

    void announceWin(const std::string& name) {
        std::cout << color::bold << color::green
                  << "  🎉 " << name << " wins!\n" << color::reset;
    }

    void printHelp() {
        std::cout << color::dim
                  << "  Commands: 1-9 place mark, u undo, r redo, h help, q quit\n"
                  << color::reset;
    }

    Scoreboard scoreboard_;
};

} // namespace ttt

// ----------------------------------------------------------------------------
// main(): program entry point. Just creates a Game and runs it.
// ----------------------------------------------------------------------------
int main() {
    using namespace ttt;
    Game g;
    g.run();
    return 0;   // 0 means "success"
}
