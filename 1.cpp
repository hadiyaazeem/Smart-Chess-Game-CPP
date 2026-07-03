#include <iostream>
#include <string>
#include <cmath> 
#include <fstream>
#include <cctype>
#include <windows.h>

using namespace std;

// --- Forward Declarations ---
class Board;
class Piece;

// --- Console Color System ---
enum ConsoleColor {
    COL_DEFAULT = 7,   // Light Gray (normal)
    COL_WHITE_PIECE = 15,  // Bright White (White pieces)
    COL_BLACK_PIECE = 9,   // Bright Blue (Black pieces)
    COL_BORDER = 8,   // Dark Gray (board grid/lines)
    COL_LABEL = 11,  // Cyan (row/col labels)
    COL_ERROR = 12,  // Red (errors)
    COL_SUCCESS = 10,  // Green (successful/normal moves)
    COL_INFO = 14,  // Yellow (captures, special moves)
    COL_CHECK = 13,  // Magenta (check/checkmate/stalemate)
    COL_TITLE = 11,  // Cyan (menu titles/headers)
    COL_SCORE_WHITE = 15,  // Bright White (white score)
    COL_SCORE_BLACK = 9    // Bright Blue (black score)
};

void setColor(int color) {
    SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), color);
}

void resetColor() {
    setColor(COL_DEFAULT);
}

// --- Base Piece Class ---
class Piece {
public:
    bool isWhite;
    char symbol;
    bool hasMoved;

    Piece(bool w = true, char s = ' ') { isWhite = w; symbol = s; hasMoved = false; }
    virtual ~Piece() {}

    virtual bool isValidMove(Board& board, int sr, int sc, int dr, int dc) { return false; }
};

// --- Derived Piece Classes ---
class BlankPiece : public Piece {
public:
    BlankPiece() : Piece(true, ' ') {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override { return false; }
};

class Pawn : public Piece {
public:
    Pawn(bool w) : Piece(w, (w ? 'P' : 'p')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

class Rook : public Piece {
public:
    Rook(bool w) : Piece(w, (w ? 'R' : 'r')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

class Knight : public Piece {
public:
    Knight(bool w) : Piece(w, (w ? 'N' : 'n')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

class Bishop : public Piece {
public:
    Bishop(bool w) : Piece(w, (w ? 'B' : 'b')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

class Queen : public Piece {
public:
    Queen(bool w) : Piece(w, (w ? 'Q' : 'q')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

class King : public Piece {
public:
    King(bool w) : Piece(w, (w ? 'K' : 'k')) {}
    bool isValidMove(Board& board, int sr, int sc, int dr, int dc) override;
};

// --- Board Class ---
class Board {
public:
    Piece* squares[8][8];
    int enPassantTargetRow;
    int enPassantTargetCol;
    int halfMoveClock;
    int fullMoveNumber;
    int whiteScore;
    int blackScore;

    // NEW: Capture tracking
    string whiteCaptures;
    string blackCaptures;

    Board();
    ~Board();
    void setupPieces();
    void printBoard();

    // Core Logic Functions
    Board* clone();
    bool isPathClear(int sr, int sc, int dr, int dc);
    string getBoardHash();

    // Check Validation Functions
    pair<int, int> getKingPos(bool whiteKing);
    bool isSquareAttacked(int r, int c, bool byWhite);
    bool hasValidMove(bool whiteToMove);
    bool isInCheck(bool whiteKing);

    // Promotion function
    Piece* createPromotionPiece(char choice, bool isWhite);

    bool movePiece(int sr, int sc, int dr, int dc, bool whiteTurn, char promotionChoice = 'Q');
    bool isCheckmate(bool whiteKing);
    bool isStalemate(bool whiteKing);

    // Score functions
    void updateScores(Piece* capturedPiece);
    void displayScores();

    // NEW: Capture announcement functions
    void announceCapture(Piece* capturedPiece, bool capturerIsWhite);
    void displayCaptureHistory();
};

// --- Board Implementation ---

Board::Board() {
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            squares[i][j] = new BlankPiece();
    enPassantTargetRow = -1;
    enPassantTargetCol = -1;
    halfMoveClock = 0;
    fullMoveNumber = 1;
    whiteScore = 0;
    blackScore = 0;
    whiteCaptures = "";
    blackCaptures = "";
}

Board::~Board() {
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++)
            delete squares[i][j];
}

void Board::setupPieces() {
    for (int i = 0; i < 8; i++)
        for (int j = 0; j < 8; j++) {
            delete squares[i][j];
            squares[i][j] = new BlankPiece();
        }

    // White (Rows 6 & 7)
    for (int i = 0; i < 8; i++) squares[6][i] = new Pawn(true);
    squares[7][0] = new Rook(true); squares[7][7] = new Rook(true);
    squares[7][1] = new Knight(true); squares[7][6] = new Knight(true);
    squares[7][2] = new Bishop(true); squares[7][5] = new Bishop(true);
    squares[7][3] = new Queen(true); squares[7][4] = new King(true);

    // Black (Rows 0 & 1)
    for (int i = 0; i < 8; i++) squares[1][i] = new Pawn(false);
    squares[0][0] = new Rook(false); squares[0][7] = new Rook(false);
    squares[0][1] = new Knight(false); squares[0][6] = new Knight(false);
    squares[0][2] = new Bishop(false); squares[0][5] = new Bishop(false);
    squares[0][3] = new Queen(false); squares[0][4] = new King(false);

    // Reset scores and captures
    whiteScore = 0;
    blackScore = 0;
    whiteCaptures = "";
    blackCaptures = "";
}

void Board::printBoard() {
    cout << "\n";
    setColor(COL_LABEL);
    cout << "      a   b   c   d   e   f   g   h\n";
    setColor(COL_BORDER);
    cout << "    +---+---+---+---+---+---+---+---+\n";

    for (int i = 0; i < 8; i++) {
        setColor(COL_LABEL);
        cout << "  " << 8 - i << " ";
        setColor(COL_BORDER);
        cout << "|";
        for (int j = 0; j < 8; j++) {
            Piece* pc = squares[i][j];
            if (pc->symbol == ' ') {
                cout << "   ";
            }
            else if (pc->isWhite) {
                cout << " ";
                setColor(COL_WHITE_PIECE);
                cout << pc->symbol;
                setColor(COL_BORDER);
                cout << " ";
            }
            else {
                cout << " ";
                setColor(COL_BLACK_PIECE);
                cout << pc->symbol;
                setColor(COL_BORDER);
                cout << " ";
            }
            cout << "|";
        }
        setColor(COL_LABEL);
        cout << " " << 8 - i << "\n";
        setColor(COL_BORDER);
        cout << "    +---+---+---+---+---+---+---+---+\n";
    }
    setColor(COL_LABEL);
    cout << "      a   b   c   d   e   f   g   h\n\n";
    resetColor();
}

bool Board::isPathClear(int sr, int sc, int dr, int dc) {
    int deltaRow = (dr - sr) == 0 ? 0 : (dr - sr) / abs(dr - sr);
    int deltaCol = (dc - sc) == 0 ? 0 : (dc - sc) / abs(dc - sc);

    int r = sr + deltaRow;
    int c = sc + deltaCol;

    while (r != dr || c != dc) {
        if (squares[r][c]->symbol != ' ') return false;
        r += deltaRow;
        c += deltaCol;
    }
    return true;
}

string Board::getBoardHash() {
    string hash = "";
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            hash += squares[i][j]->symbol;
        }
    }
    hash += (squares[7][4]->hasMoved ? "1" : "0");
    hash += (squares[7][0]->hasMoved ? "1" : "0");
    hash += (squares[7][7]->hasMoved ? "1" : "0");
    hash += (squares[0][4]->hasMoved ? "1" : "0");
    hash += (squares[0][0]->hasMoved ? "1" : "0");
    hash += (squares[0][7]->hasMoved ? "1" : "0");
    hash += to_string(enPassantTargetCol);

    return hash;
}

// Promotion piece creation function
Piece* Board::createPromotionPiece(char choice, bool isWhite) {
    switch (tolower(choice)) {
    case 'q':
        return new Queen(isWhite);
    case 'r':
        return new Rook(isWhite);
    case 'b':
        return new Bishop(isWhite);
    case 'n':
        return new Knight(isWhite);
    default:
        return new Queen(isWhite);
    }
}

void Board::updateScores(Piece* capturedPiece) {
    if (capturedPiece == nullptr || capturedPiece->symbol == ' ') return;

    int points = 0;
    char piece = capturedPiece->symbol;

    switch (tolower(piece)) {
    case 'p': points = 1; break;
    case 'n': points = 3; break;
    case 'b': points = 3; break;
    case 'r': points = 5; break;
    case 'q': points = 9; break;
    default: points = 0;
    }

    if (capturedPiece->isWhite) {
        blackScore += points;
    }
    else {
        whiteScore += points;
    }
}

void Board::displayScores() {
    setColor(COL_TITLE);
    cout << "\n=== SCORE BOARD ===\n";
    setColor(COL_SCORE_WHITE);
    cout << "White Score: ";
    setColor(COL_DEFAULT);
    cout << whiteScore << " points\n";
    setColor(COL_SCORE_BLACK);
    cout << "Black Score: ";
    setColor(COL_DEFAULT);
    cout << blackScore << " points\n";
    setColor(COL_TITLE);
    cout << "==================\n\n";
    resetColor();
}

// NEW: Capture announcement function
void Board::announceCapture(Piece* capturedPiece, bool capturerIsWhite) {
    if (capturedPiece == nullptr || capturedPiece->symbol == ' ') return;

    string capturer = capturerIsWhite ? "WHITE" : "BLACK";
    string pieceName;

    switch (tolower(capturedPiece->symbol)) {
    case 'p': pieceName = "PAWN"; break;
    case 'r': pieceName = "ROOK"; break;
    case 'n': pieceName = "KNIGHT"; break;
    case 'b': pieceName = "BISHOP"; break;
    case 'q': pieceName = "QUEEN"; break;
    case 'k': pieceName = "KING"; break;
    default: pieceName = "PIECE"; break;
    }

    // Add to capture history
    if (capturerIsWhite) {
        whiteCaptures += capturedPiece->symbol;
    }
    else {
        blackCaptures += capturedPiece->symbol;
    }

    setColor(COL_INFO);
    cout << ">>> *** " << capturer << " captured " << pieceName << "! *** <<<\n";
    resetColor();
}

// NEW: Display capture history
void Board::displayCaptureHistory() {
    setColor(COL_TITLE);
    cout << "\n=== CAPTURE HISTORY ===\n";
    setColor(COL_SCORE_WHITE);
    cout << "White captured: ";
    resetColor();
    if (whiteCaptures.empty()) {
        cout << "None";
    }
    else {
        for (char piece : whiteCaptures) {
            setColor(COL_BLACK_PIECE);
            cout << piece << " ";
        }
        resetColor();
    }
    setColor(COL_SCORE_BLACK);
    cout << "\nBlack captured: ";
    resetColor();
    if (blackCaptures.empty()) {
        cout << "None";
    }
    else {
        for (char piece : blackCaptures) {
            setColor(COL_WHITE_PIECE);
            cout << piece << " ";
        }
        resetColor();
    }
    setColor(COL_TITLE);
    cout << "\n=======================\n";
    resetColor();
}

Board* Board::clone() {
    Board* newBoard = new Board();

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            delete newBoard->squares[i][j];
        }
    }

    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* originalPiece = this->squares[i][j];

            if (originalPiece->symbol == ' ')
                newBoard->squares[i][j] = new BlankPiece();
            else if (originalPiece->symbol == 'P' || originalPiece->symbol == 'p')
                newBoard->squares[i][j] = new Pawn(originalPiece->isWhite);
            else if (originalPiece->symbol == 'R' || originalPiece->symbol == 'r')
                newBoard->squares[i][j] = new Rook(originalPiece->isWhite);
            else if (originalPiece->symbol == 'N' || originalPiece->symbol == 'n')
                newBoard->squares[i][j] = new Knight(originalPiece->isWhite);
            else if (originalPiece->symbol == 'B' || originalPiece->symbol == 'b')
                newBoard->squares[i][j] = new Bishop(originalPiece->isWhite);
            else if (originalPiece->symbol == 'Q' || originalPiece->symbol == 'q')
                newBoard->squares[i][j] = new Queen(originalPiece->isWhite);
            else if (originalPiece->symbol == 'K' || originalPiece->symbol == 'k')
                newBoard->squares[i][j] = new King(originalPiece->isWhite);
            else
                newBoard->squares[i][j] = new BlankPiece();

            newBoard->squares[i][j]->hasMoved = originalPiece->hasMoved;
        }
    }

    newBoard->enPassantTargetRow = this->enPassantTargetRow;
    newBoard->enPassantTargetCol = this->enPassantTargetCol;
    newBoard->halfMoveClock = this->halfMoveClock;
    newBoard->fullMoveNumber = this->fullMoveNumber;
    newBoard->whiteScore = this->whiteScore;
    newBoard->blackScore = this->blackScore;
    newBoard->whiteCaptures = this->whiteCaptures;
    newBoard->blackCaptures = this->blackCaptures;

    return newBoard;
}

pair<int, int> Board::getKingPos(bool whiteKing) {
    char kingSymbol = whiteKing ? 'K' : 'k';
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (squares[i][j]->symbol == kingSymbol) {
                return { i, j };
            }
        }
    }
    return { -1, -1 };
}

bool Board::isSquareAttacked(int r, int c, bool byWhite) {
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            Piece* attacker = squares[i][j];

            if (attacker->symbol == ' ' || attacker->isWhite != byWhite) continue;

            // Special case for pawn attacks
            if (attacker->symbol == 'P' || attacker->symbol == 'p') {
                int dir = attacker->isWhite ? -1 : 1;
                if (abs(c - j) == 1 && r == i + dir) return true;
                continue;
            }

            if (attacker->isValidMove(*this, i, j, r, c)) {
                return true;
            }
        }
    }
    return false;
}

bool Board::isInCheck(bool whiteKing) {
    pair<int, int> kingPos = getKingPos(whiteKing);
    return isSquareAttacked(kingPos.first, kingPos.second, !whiteKing);
}

bool Board::hasValidMove(bool whiteToMove) {
    for (int sr = 0; sr < 8; sr++) {
        for (int sc = 0; sc < 8; sc++) {
            Piece* p = squares[sr][sc];
            if (p->symbol != ' ' && p->isWhite == whiteToMove) {
                for (int dr = 0; dr < 8; dr++) {
                    for (int dc = 0; dc < 8; dc++) {
                        if (p->isValidMove(*this, sr, sc, dr, dc)) {
                            Piece* target = squares[dr][dc];
                            if (target->symbol != ' ' && target->isWhite == p->isWhite)
                                continue;

                            // Test the move on a temporary board
                            Board* tempBoard = this->clone();

                            // Handle special moves
                            bool isEnPassant = false;
                            bool isCastling = false;
                            bool isPromotion = false;

                            // En passant capture
                            if ((p->symbol == 'P' || p->symbol == 'p') &&
                                target->symbol == ' ' && abs(dc - sc) == 1) {
                                if (dr == enPassantTargetRow && dc == enPassantTargetCol) {
                                    isEnPassant = true;
                                    delete tempBoard->squares[sr][dc];
                                    tempBoard->squares[sr][dc] = new BlankPiece();
                                }
                            }

                            // Castling
                            if ((p->symbol == 'K' || p->symbol == 'k') && abs(dc - sc) == 2) {
                                isCastling = true;
                                // Move rook
                                int rookCol = (dc > sc) ? 7 : 0;
                                int newRookCol = (dc > sc) ? 5 : 3;
                                Piece* rook = tempBoard->squares[sr][rookCol];
                                delete tempBoard->squares[sr][newRookCol];
                                tempBoard->squares[sr][newRookCol] = rook;
                                tempBoard->squares[sr][rookCol] = new BlankPiece();
                            }

                            // Promotion - always promote to Queen for validation
                            if ((p->symbol == 'P' || p->symbol == 'p') &&
                                ((p->isWhite && dr == 0) || (!p->isWhite && dr == 7))) {
                                isPromotion = true;
                            }

                            // Make the move on temp board
                            delete tempBoard->squares[dr][dc];
                            tempBoard->squares[dr][dc] = tempBoard->squares[sr][sc];
                            tempBoard->squares[sr][sc] = new BlankPiece();

                            // Handle promotion on temp board
                            if (isPromotion) {
                                delete tempBoard->squares[dr][dc];
                                tempBoard->squares[dr][dc] = new Queen(whiteToMove);
                            }

                            // Check if king is safe after move
                            if (!tempBoard->isInCheck(whiteToMove)) {
                                delete tempBoard;
                                return true;
                            }
                            delete tempBoard;
                        }
                    }
                }
            }
        }
    }
    return false;
}

bool Board::isCheckmate(bool whiteKing) {
    return isInCheck(whiteKing) && !hasValidMove(whiteKing);
}

bool Board::isStalemate(bool whiteKing) {
    return !isInCheck(whiteKing) && !hasValidMove(whiteKing);
}

bool Board::movePiece(int sr, int sc, int dr, int dc, bool whiteTurn, char promotionChoice) {
    if (sr < 0 || sr>7 || sc < 0 || sc>7 || dr < 0 || dr>7 || dc < 0 || dc>7) {
        setColor(COL_ERROR);
        cout << "Error: Invalid coordinates. Please use coordinates between a1 to h8.\n";
        resetColor();
        return false;
    }

    Piece* p = squares[sr][sc];
    if (p->symbol == ' ') {
        setColor(COL_ERROR);
        cout << "Error: No piece at source position.\n";
        resetColor();
        return false;
    }

    if (p->isWhite != whiteTurn) {
        setColor(COL_ERROR);
        cout << "Error: It's not your piece's turn. It's "
            << (whiteTurn ? "White" : "Black") << "'s turn.\n";
        resetColor();
        return false;
    }

    Piece* target = squares[dr][dc];
    if (target->symbol != ' ' && target->isWhite == p->isWhite) {
        setColor(COL_ERROR);
        cout << "Error: Cannot capture your own piece.\n";
        resetColor();
        return false;
    }

    // Validate the move
    if (!p->isValidMove(*this, sr, sc, dr, dc)) {
        string pieceName;
        switch (toupper(p->symbol)) {
        case 'P': pieceName = "Pawn"; break;
        case 'R': pieceName = "Rook"; break;
        case 'N': pieceName = "Knight"; break;
        case 'B': pieceName = "Bishop"; break;
        case 'Q': pieceName = "Queen"; break;
        case 'K': pieceName = "King"; break;
        default: pieceName = "Piece";
        }

        setColor(COL_ERROR);
        // More specific error messages for common cases
        if (p->symbol == 'P' || p->symbol == 'p') {
            // Pawn specific errors
            if (dc == sc) {
                // Forward move
                int dir = p->isWhite ? -1 : 1;
                if (dr == sr + dir) {
                    if (target->symbol != ' ') {
                        cout << "Error: Pawn cannot move forward onto occupied square.\n";
                    }
                }
                else if (dr == sr + (2 * dir)) {
                    if (sr != (p->isWhite ? 6 : 1)) {
                        cout << "Error: Pawn can only move two squares from its starting position.\n";
                    }
                    else if (!isPathClear(sr, sc, dr, dc)) {
                        cout << "Error: Pawn cannot jump over pieces.\n";
                    }
                }
            }
            else if (abs(dc - sc) == 1) {
                // Diagonal capture
                if (dr != sr + (p->isWhite ? -1 : 1)) {
                    cout << "Error: Pawn must move forward diagonally to capture.\n";
                }
                else if (target->symbol == ' ') {
                    // Check for en passant
                    if (!(dr == enPassantTargetRow && dc == enPassantTargetCol)) {
                        cout << "Error: Pawn can only capture diagonally if opponent's piece is present.\n";
                    }
                }
            }
        }
        else {
            cout << "Error: Invalid move for " << pieceName << ".\n";
        }
        resetColor();
        return false;
    }

    // Handle special moves before validation
    bool isEnPassant = false;
    bool isCastling = false;
    bool isPromotion = false;

    // En passant setup
    if ((p->symbol == 'P' || p->symbol == 'p') && abs(dc - sc) == 1 && target->symbol == ' ') {
        if (dr == enPassantTargetRow && dc == enPassantTargetCol) {
            isEnPassant = true;
        }
    }

    // Castling setup
    if ((p->symbol == 'K' || p->symbol == 'k') && abs(dc - sc) == 2) {
        isCastling = true;
        // Check if castling is actually valid
        if (!p->isValidMove(*this, sr, sc, dr, dc)) {
            setColor(COL_ERROR);
            cout << "Error: Castling is not allowed in this position.\n";
            resetColor();
            return false;
        }
    }

    // Promotion setup
    if ((p->symbol == 'P' || p->symbol == 'p') &&
        ((p->isWhite && dr == 0) || (!p->isWhite && dr == 7))) {
        isPromotion = true;
    }

    // KING SAFETY/CHECK VALIDATION
    Board* tempBoard = this->clone();

    // Handle special moves on temp board
    if (isEnPassant) {
        delete tempBoard->squares[sr][dc];
        tempBoard->squares[sr][dc] = new BlankPiece();
    }

    if (isCastling) {
        // Move rook on temp board
        int rookCol = (dc > sc) ? 7 : 0;
        int newRookCol = (dc > sc) ? 5 : 3;
        Piece* rook = tempBoard->squares[sr][rookCol];
        delete tempBoard->squares[sr][newRookCol];
        tempBoard->squares[sr][newRookCol] = rook;
        tempBoard->squares[sr][rookCol] = new BlankPiece();
        rook->hasMoved = true;
    }

    // Make the move on temp board
    delete tempBoard->squares[dr][dc];
    tempBoard->squares[dr][dc] = tempBoard->squares[sr][sc];
    tempBoard->squares[sr][sc] = new BlankPiece();

    // Handle promotion on temp board
    if (isPromotion) {
        delete tempBoard->squares[dr][dc];
        tempBoard->squares[dr][dc] = new Queen(whiteTurn);
    }

    // Check if king is safe after move
    if (tempBoard->isInCheck(whiteTurn)) {
        setColor(COL_ERROR);
        cout << "!!! Error: This move leaves your King in check! !!!\n";
        resetColor();
        delete tempBoard;
        return false;
    }
    delete tempBoard;

    // EXECUTE MOVE ON REAL BOARD

    // Update score if capturing a piece
    if (target->symbol != ' ' && !isEnPassant) {
        updateScores(target);
        announceCapture(target, whiteTurn);  // NEW: Announce capture
    }

    // Handle en passant capture
    if (isEnPassant) {
        int capturedPawnRow = whiteTurn ? dr + 1 : dr - 1;
        Piece* capturedPawn = squares[capturedPawnRow][dc];
        updateScores(capturedPawn);
        announceCapture(capturedPawn, whiteTurn);  // NEW: Announce capture
        delete squares[capturedPawnRow][dc];
        squares[capturedPawnRow][dc] = new BlankPiece();
        setColor(COL_INFO);
        cout << "*** EN PASSANT CAPTURE! ***\n";
        resetColor();
    }

    // Handle castling
    if (isCastling) {
        int rookCol = (dc > sc) ? 7 : 0;
        int newRookCol = (dc > sc) ? 5 : 3;
        Piece* rook = squares[sr][rookCol];
        delete squares[sr][newRookCol];
        squares[sr][newRookCol] = rook;
        squares[sr][rookCol] = new BlankPiece();
        rook->hasMoved = true;
        setColor(COL_INFO);
        cout << "*** CASTLING! ***\n";
        resetColor();
    }

    // Handle promotion - FIXED: Properly remove pawn and create new piece
    if (isPromotion) {
        // Remove pawn from source
        delete squares[sr][sc];
        squares[sr][sc] = new BlankPiece();

        // Create promoted piece at destination
        delete squares[dr][dc];
        squares[dr][dc] = createPromotionPiece(promotionChoice, whiteTurn);

        string pieceName;
        switch (tolower(promotionChoice)) {
        case 'q': pieceName = "QUEEN"; break;
        case 'r': pieceName = "ROOK"; break;
        case 'b': pieceName = "BISHOP"; break;
        case 'n': pieceName = "KNIGHT"; break;
        default: pieceName = "QUEEN"; break;
        }
        setColor(COL_INFO);
        cout << "*** PAWN PROMOTED TO " << pieceName << "! ***\n";
        resetColor();
    }
    else {
        // Execute basic move
        delete squares[dr][dc];
        squares[dr][dc] = p;
        squares[sr][sc] = new BlankPiece();
        p->hasMoved = true;
    }

    // Update half-move clock for 50-move rule
    if ((p->symbol == 'P' || p->symbol == 'p') || target->symbol != ' ') {
        halfMoveClock = 0;
    }
    else {
        halfMoveClock++;
    }

    // Set en passant target for next move
    enPassantTargetRow = -1;
    enPassantTargetCol = -1;
    if ((p->symbol == 'P' || p->symbol == 'p') && abs(dr - sr) == 2) {
        enPassantTargetRow = (dr + sr) / 2;
        enPassantTargetCol = dc;
    }

    // Update full move number after black's move
    if (!whiteTurn) {
        fullMoveNumber++;
    }

    setColor(COL_SUCCESS);
    cout << "Move successful: "
        << char('a' + sc) << (8 - sr) << " -> "
        << char('a' + dc) << (8 - dr) << "\n";
    resetColor();
    return true;
}

// --- Piece Logic Implementation ---

bool Pawn::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    int dir = isWhite ? -1 : 1;
    Piece* target = board.squares[dr][dc];

    // 1. Forward move
    if (dc == sc && dr == sr + dir && target->symbol == ' ') return true;

    // 2. Double move from starting position
    int startRow = isWhite ? 6 : 1;
    if (dc == sc && sr == startRow && dr == sr + (2 * dir) &&
        target->symbol == ' ' && board.squares[sr + dir][sc]->symbol == ' ') return true;

    // 3. Normal capture
    if (abs(dc - sc) == 1 && dr == sr + dir && target->symbol != ' ' && target->isWhite != isWhite)
        return true;

    // 4. En passant capture
    if (abs(dc - sc) == 1 && dr == sr + dir && target->symbol == ' ') {
        if (dr == board.enPassantTargetRow && dc == board.enPassantTargetCol) {
            return true;
        }
    }

    // 5. Promotion move - always valid if reaching last rank
    if ((isWhite && dr == 0) || (!isWhite && dr == 7)) {
        return true;
    }

    return false;
}

bool Rook::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    if (sr != dr && sc != dc) return false;
    return board.isPathClear(sr, sc, dr, dc);
}

bool Knight::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    int r = abs(dr - sr);
    int c = abs(dc - sc);
    return (r == 2 && c == 1) || (r == 1 && c == 2);
}

bool Bishop::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    if (abs(dr - sr) != abs(dc - sc)) return false;
    return board.isPathClear(sr, sc, dr, dc);
}

bool Queen::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    bool straight = (sr == dr || sc == dc);
    bool diagonal = (abs(dr - sr) == abs(dc - sc));

    if (!straight && !diagonal) return false;
    return board.isPathClear(sr, sc, dr, dc);
}

bool King::isValidMove(Board& board, int sr, int sc, int dr, int dc) {
    // Normal king move
    if (abs(dr - sr) <= 1 && abs(dc - sc) <= 1) {
        return true;
    }

    // Castling
    if (!hasMoved && sr == dr && abs(dc - sc) == 2) {
        // Kingside castling
        if (dc == 6 && board.squares[sr][7]->symbol == (isWhite ? 'R' : 'r') &&
            !board.squares[sr][7]->hasMoved) {
            return board.isPathClear(sr, sc, sr, 7) &&
                !board.isSquareAttacked(sr, sc, !isWhite) &&
                !board.isSquareAttacked(sr, 5, !isWhite) &&
                !board.isSquareAttacked(sr, 6, !isWhite);
        }
        // Queenside castling
        if (dc == 2 && board.squares[sr][0]->symbol == (isWhite ? 'R' : 'r') &&
            !board.squares[sr][0]->hasMoved) {
            return board.isPathClear(sr, sc, sr, 0) &&
                !board.isSquareAttacked(sr, sc, !isWhite) &&
                !board.isSquareAttacked(sr, 3, !isWhite) &&
                !board.isSquareAttacked(sr, 2, !isWhite);
        }
    }

    return false;
}

// --- Game Class and Main Function ---

class Game {
private:
    string positionHistory[100];
    int historyCount;
    string highScoreFile;

public:
    Board board;
    bool whiteTurn;

    Game() {
        whiteTurn = true;
        board.setupPieces();
        historyCount = 0;
        positionHistory[historyCount++] = board.getBoardHash();
        highScoreFile = "chess_highscores.txt";
    }

    // Simple high score functions
    void saveHighScore(int whiteScore, int blackScore, string winner) {
        ofstream file(highScoreFile, ios::app);
        if (file.is_open()) {
            file << "White: " << whiteScore << " | Black: " << blackScore << " | Winner: " << winner << endl;
            file << "------------------------" << endl;
            file.close();
        }
    }

    void displayHighScores() {
        ifstream file(highScoreFile);
        system("cls");
        setColor(COL_TITLE);
        cout << "=== CHESS HIGH SCORES ===\n\n";
        resetColor();

        if (!file.is_open()) {
            cout << "No high scores recorded yet.\n";
            return;
        }

        string line;
        int gameCount = 0;

        while (getline(file, line)) {
            cout << line << endl;
            gameCount++;
        }

        if (gameCount == 0) {
            cout << "No high scores recorded yet.\n";
        }

        file.close();
    }

    void clearHighScores() {
        ofstream file(highScoreFile, ios::trunc);
        file.close();
        setColor(COL_SUCCESS);
        cout << "High scores cleared successfully!\n";
        resetColor();
    }

    bool isThreefoldRepetition() {
        string currentHash = board.getBoardHash();
        int count = 0;
        for (int i = 0; i < historyCount; i++) {
            if (positionHistory[i] == currentHash) {
                count++;
            }
        }
        return count >= 3;
    }

    // Function to get promotion choice from user
    char getPromotionChoice(bool isWhite) {
        char choice;
        setColor(COL_INFO);
        cout << "\n*** PAWN PROMOTION! ***\n";
        resetColor();
        cout << "Choose piece to promote to:\n";
        cout << "Q - Queen\n";
        cout << "R - Rook\n";
        cout << "B - Bishop\n";
        cout << "N - Knight\n";
        cout << "Enter your choice (Q/R/B/N): ";
        cin >> choice;

        // Validate input
        while (choice != 'Q' && choice != 'q' && choice != 'R' && choice != 'r' &&
            choice != 'B' && choice != 'b' && choice != 'N' && choice != 'n') {
            setColor(COL_ERROR);
            cout << "Invalid choice! Enter Q, R, B, or N: ";
            resetColor();
            cin >> choice;
        }

        return choice;
    }

    void displayMenu() {
        setColor(COL_TITLE);
        cout << "==============================================\n";
        cout << "              WELCOME TO CHESS GAME           \n";
        cout << "==============================================\n\n\n";


        cout << "==============================================\n";
        cout << "                GAME INSTRUCTIONS            \n";
        cout << "==============================================\n";
        resetColor();
        cout << "1. Move Format: Enter moves as 'e2 e4' (from to)\n";
        cout << "2. Special Moves:\n";
        cout << "   - Castling: Move king two squares towards rook\n";
        cout << "   - En Passant: Capture pawn that moved two squares\n";
        cout << "   - Promotion: Pawn reaches last rank becomes Queen/Rook/Bishop/Knight\n";
        cout << "3. Game Rules:\n";
        cout << "   - Checkmate: King is in check with no escape\n";
        cout << "   - Stalemate: No legal moves but king not in check\n";
        cout << "   - 50-move rule: Draw after 50 moves without capture/pawn move\n";
        cout << "   - Threefold repetition: Draw if same position repeats 3 times\n";
        cout << "4. Scoring: Pawn=1, Knight/Bishop=3, Rook=5, Queen=9 points\n";
        cout << "5. Capture announcements show which pieces were captured\n";

        setColor(COL_TITLE);
        cout << "MAIN MENU:\n";
        resetColor();
        cout << "1. Start New Game\n";
        cout << "2. View Current Scores\n";
        cout << "3. View Capture History\n";
        cout << "4. View High Scores\n";
        cout << "5. Clear High Scores\n";
        cout << "6. Exit\n";
        setColor(COL_INFO);
        cout << "Enter your choice (1-6): ";
        resetColor();
    }

    void playGame() {
        string from, to;
        while (true) {
            board.printBoard();
            board.displayCaptureHistory();  // Show capture history
            board.displayScores();

            // Check game end conditions
            if (board.isCheckmate(whiteTurn)) {
                string winner = whiteTurn ? "Black" : "White";
                setColor(COL_CHECK);
                cout << "\n*** CHECKMATE! " << winner << " wins! ***\n";
                resetColor();
                board.displayScores();

                // Save high score when game ends
                saveHighScore(board.whiteScore, board.blackScore, winner);
                break;
            }

            if (board.isStalemate(whiteTurn)) {
                setColor(COL_CHECK);
                cout << "\n*** STALEMATE! Draw! ***\n";
                resetColor();
                board.displayScores();

                // Save high score for draw game
                saveHighScore(board.whiteScore, board.blackScore, "Draw");
                break;
            }

            if (board.halfMoveClock >= 100) {
                setColor(COL_CHECK);
                cout << "\n*** DRAW by 50-move rule! ***\n";
                resetColor();
                board.displayScores();

                // Save high score for draw game
                saveHighScore(board.whiteScore, board.blackScore, "Draw - 50 Move Rule");
                break;
            }

            if (isThreefoldRepetition()) {
                setColor(COL_CHECK);
                cout << "\n*** DRAW by threefold repetition! ***\n";
                resetColor();
                board.displayScores();

                // Save high score for draw game
                saveHighScore(board.whiteScore, board.blackScore, "Draw - Threefold Repetition");
                break;
            }

            if (board.isInCheck(whiteTurn)) {
                setColor(COL_CHECK);
                cout << "\n*** CHECK! ***\n";
                resetColor();
            }

            setColor(whiteTurn ? COL_WHITE_PIECE : COL_BLACK_PIECE);
            cout << (whiteTurn ? "White" : "Black");
            resetColor();
            cout << "'s move (e.g., e2 e4, 'menu' for main menu, 'exit' to end game): ";
            cin >> from;

            // NEW: Exit functionality
            if (from == "exit") {
                char saveChoice;
                cout << "\nDo you want to save current game scores before exiting? (y/n): ";
                cin >> saveChoice;
                if (saveChoice == 'y' || saveChoice == 'Y') {
                    string winnerStatus = "Game ended by " + string(whiteTurn ? "White" : "Black");
                    saveHighScore(board.whiteScore, board.blackScore, winnerStatus);
                    setColor(COL_SUCCESS);
                    cout << "Game scores saved!\n";
                    resetColor();
                }
                cout << "Game ended. Returning to main menu...\n";
                break;
            }

            if (from == "menu") {
                // Ask if user wants to save current game as high score
                char saveChoice;
                cout << "\nDo you want to save current game scores? (y/n): ";
                cin >> saveChoice;
                if (saveChoice == 'y' || saveChoice == 'Y') {
                    saveHighScore(board.whiteScore, board.blackScore, "Incomplete Game");
                    setColor(COL_SUCCESS);
                    cout << "Game scores saved!\n";
                    resetColor();
                }
                break;
            }
            cin >> to;

            // NEW: Also check 'to' for exit command
            if (to == "exit") {
                char saveChoice;
                cout << "\nDo you want to save current game scores before exiting? (y/n): ";
                cin >> saveChoice;
                if (saveChoice == 'y' || saveChoice == 'Y') {
                    string winnerStatus = "Game ended by " + string(whiteTurn ? "White" : "Black");
                    saveHighScore(board.whiteScore, board.blackScore, winnerStatus);
                    setColor(COL_SUCCESS);
                    cout << "Game scores saved!\n";
                    resetColor();
                }
                cout << "Game ended. Returning to main menu...\n";
                break;
            }

            if (from.length() != 2 || to.length() != 2) {
                setColor(COL_ERROR);
                cout << "Error: Invalid format. Use format like 'e2 e4' (letter followed by number).\n";
                cout << "Examples: e2 e4, g1 f3, a7 a8\n";
                resetColor();
                continue;
            }

            // Validate input characters
            if (from[0] < 'a' || from[0] > 'h' || to[0] < 'a' || to[0] > 'h') {
                setColor(COL_ERROR);
                cout << "Error: File must be a letter between 'a' and 'h'.\n";
                resetColor();
                continue;
            }

            if (from[1] < '1' || from[1] > '8' || to[1] < '1' || to[1] > '8') {
                setColor(COL_ERROR);
                cout << "Error: Rank must be a number between '1' and '8'.\n";
                resetColor();
                continue;
            }

            int sr = 8 - (from[1] - '0');
            int sc = from[0] - 'a';
            int dr = 8 - (to[1] - '0');
            int dc = to[0] - 'a';

            // Check if this is a promotion move
            char promotionChoice = 'Q'; // Default
            Piece* movingPiece = board.squares[sr][sc];
            if ((movingPiece->symbol == 'P' || movingPiece->symbol == 'p') &&
                ((movingPiece->isWhite && dr == 0) || (!movingPiece->isWhite && dr == 7))) {
                promotionChoice = getPromotionChoice(whiteTurn);
            }

            if (board.movePiece(sr, sc, dr, dc, whiteTurn, promotionChoice)) {
                // Add position to history
                if (historyCount < 100) {
                    positionHistory[historyCount++] = board.getBoardHash();
                }
                whiteTurn = !whiteTurn;
            }
            // Error messages are now shown in movePiece function itself
        }
    }

    void start() {
        int choice;
        do {
            system("cls");
            displayMenu();
            cin >> choice;

            switch (choice) {
            case 1:
                system("cls");
                setColor(COL_SUCCESS);
                cout << "Starting New Game...\n\n";
                resetColor();
                board.setupPieces();
                whiteTurn = true;
                historyCount = 0;
                positionHistory[historyCount++] = board.getBoardHash();
                playGame();
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                break;

            case 2:
                system("cls");
                setColor(COL_TITLE);
                cout << "CURRENT SCORES:\n";
                resetColor();
                board.displayScores();
                cout << "Press Enter to continue...";
                cin.ignore();
                cin.get();
                break;

            case 3:  // View Capture History
                system("cls");
                setColor(COL_TITLE);
                cout << "CAPTURE HISTORY:\n";
                resetColor();
                board.displayCaptureHistory();
                cout << "Press Enter to continue...";
                cin.ignore();
                cin.get();
                break;

            case 4:  // View High Scores
                displayHighScores();
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                break;

            case 5:  // Clear High Scores
                system("cls");
                clearHighScores();
                cout << "\nPress Enter to continue...";
                cin.ignore();
                cin.get();
                break;

            case 6:
                setColor(COL_INFO);
                cout << "Thank you for playing Chess!\n";
                resetColor();
                break;

            default:
                setColor(COL_ERROR);
                cout << "Invalid choice! Please enter 1-6.\n";
                resetColor();
                cout << "Press Enter to continue...";
                cin.ignore();
                cin.get();
                break;
            }
        } while (choice != 6);
    }
};

int main() {
    Game g;
    g.start();
    system("pause");
    return 0;
}