# Chess Engine

This project is a chess engine implemented in C++17 with a graphical user interface powered by SDL2. It features a fully functioning set of chess rules, including special moves like en passant and castling, and uses an alpha-beta pruning algorithm for the AI opponent.

## Core Data Structures

The project uses several fundamental data structures to manage the state of the game, logic, and rendering. The most basic structures are enums. The PieceType enum defines the type of a piece, such as a pawn, knight, bishop, rook, queen, or king. The Color enum distinguishes between white and black pieces. Together, these form the Piece structure, which represents a single piece on the board and contains both its type and color. 

To track locations, the Square structure is used. It stores coordinates on the board using an 8-by-8 grid, with a rank integer for the row and a file integer for the column. These structures make it easy to pass around positions without needing to pass separate X and Y integer variables everywhere.

A Move structure combines a starting Square, a destination Square, and a promotion PieceType. This encapsulates everything needed to define a single action taken by a player or the engine. If a pawn reaches the opposite side of the board, the promotion field records what piece the pawn should become.

The Board class is the central data structure that holds the current state of the game. Internally, it uses a two-dimensional array of Piece structures to represent the 8-by-8 grid. The Board class also maintains critical metadata about the game, such as whose turn it is, the availability of castling rights for both players, the current en passant target square, and counters for the fifty-move rule. It also caches the locations of both kings to speed up check detection.

When moves are made, the Board class generates an UndoInfo structure. This structure records all the context that is lost when a move is applied, such as any captured pieces, previous castling rights, and the old en passant square. This allows the engine to easily undo moves during its search algorithm without needing to copy the entire board state for every possible move path.

For move generation, the MoveGenerator class produces vectors of Move structures. It evaluates the current Board state and determines all pseudo-legal and legal moves. A vector is used here because the number of legal moves varies significantly from position to position, and a dynamic array is the most efficient way to collect them.

The Engine class handles the AI using an alpha-beta pruning algorithm. A key data structure here is the transposition table, which is implemented as a large vector of TTEntry structures. The transposition table caches the results of previous evaluations so the engine does not have to recompute identical board positions. Each TTEntry stores a Zobrist hash of the position, the depth it was searched to, the calculated score, and the best move found in that position. Zobrist hashing uses large random integers XORed together to uniquely identify board states, which is crucial for fast lookups in the transposition table and for detecting threefold repetition draws.

Finally, the UI and game loop are managed by the Game class. It orchestrates the SDL2 rendering loop, translating pixel coordinates to Square structures to detect user clicks on the board. The MatchLogger class handles saving the results of each game. It keeps a vector of HalfMove structures, representing the white and black actions on each turn, and uses this vector to write a formatted text file in the matches directory once the game is over. For graphics, the PieceRenderer draws pieces procedurally using SDL2 geometry commands like lines, rectangles, and circles, eliminating the need for external font files or sprite sheets.
