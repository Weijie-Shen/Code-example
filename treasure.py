from __future__ import annotations
import sys
from typing import Dict, List, Tuple, Optional


class Treasure:
    """
    Represents treasure

    Attributes:
        kind: The treasure type
        amount: Number of units 
    """
    kind: str
    amount: int

    def __init__(self, kind: str, amount: int):
        self.kind = kind
        self.amount = amount

    def value(self) -> int:
        mult = {"SILVER": 1, "GOLD": 3, "DIAMOND": 5}[self.kind]
        return self.amount * mult


class Player:
    """
    Represents player

    Attributes:
        name: Player name.
        treasures: List of owned Treasure objects.
    """

    def __init__(self, name: str):
        self.name = name
        self.treasures: List[Treasure] = []

    def add_treasure(self, t: Treasure) -> None:
        #Add treasure
        self.treasures.append(t)

    def steal_lowest(self) -> Optional[Treasure]:
        """
        Remove and return the lowest-valued treasure if the player has any
        If multiple are tied, remove one randomly
        Return None if no treasure
        """
        if not self.treasures:
            return None
        lowest = min(range(len(self.treasures)), 
                     key=lambda i: self.treasures[i].value())
        return self.treasures.pop(lowest)

    def score(self) -> int:
        #Compute total score.
        return sum(t.value() for t in self.treasures)


class Piece:
    """
    Represents piece

    Attributes:
        owner: The Player who owns this piece.
        id: Unique identifier string.
        r, c: Current row/column or None/None if off board.
    """

    def __init__(self, owner: Player, pid: str, r: int, c: int):
        self.owner = owner
        self.id = pid
        self.r: Optional[int] = r
        self.c: Optional[int] = c

    def on_board(self) -> bool:
        #Return True if currently on the board
        return self.r is not None and self.c is not None

    def pos(self) -> Tuple[int, int]:
        #Return (row, col) of the piece
        assert self.on_board()
        return self.r, self.c

    def set_pos(self, r: int, c: int) -> None:
        #Update piece's position to (r, c)
        self.r, self.c = r, c

    def knock_off(self) -> None:
        #Mark this piece as off the board
        self.r = None
        self.c = None


class Board:
    """
    Represents grid

    Attributes:
        rows, cols: Board dimensions
        pieces_at: Maps (r, c) to Piece 
        treasures_at: Maps (r, c) to Treasure 
    """

    def __init__(self, rows: int, cols: int):
        self.rows = rows
        self.cols = cols
        self.pieces_at: Dict[Tuple[int, int], Piece] = {}
        self.treasures_at: Dict[Tuple[int, int], Treasure] = {}

    def in_bounds(self, r: int, c: int) -> bool:
        #Return True if (r, c) is within the board limits.
        return 0 <= r < self.rows and 0 <= c < self.cols

    def has_piece(self, r: int, c: int) -> bool:
        #Return True if a piece occupies (r, c).
        return (r, c) in self.pieces_at

    def has_treasure(self, r: int, c: int) -> bool:
        #Return True if a treasure occupies (r, c).
        return (r, c) in self.treasures_at

    def place_treasure(self, r: int, c: int, t: Treasure) -> None:
        #Place a treasure on (r, c)
        self.treasures_at[(r, c)] = t

    def take_treasure(self, r: int, c: int) -> Treasure:
        #Remove and return the treasure at (r, c)
        return self.treasures_at.pop((r, c))
    
    def place_piece(self, p: Piece) -> None:
        #Put piece p on its (r,c) 
        self.pieces_at[(p.r, p.c)] = p

    def move_piece_to(self, p: Piece, r: int, c: int) -> None:
        #Move a piece to (r, c)
        if p.on_board():
            self.pieces_at.pop((p.r, p.c), None)
        p.set_pos(r, c)
        self.pieces_at[(r, c)] = p

    def remove_piece(self, p: Piece) -> None:
        #Remove a piece from the board
        if p.on_board():
            self.pieces_at.pop((p.r, p.c), None)
        p.knock_off()



DIRS = {"N": (-1, 0), "S": (1, 0), "E": (0, 1), "W": (0, -1)}


class Game:
    """
    Coordinates parsing, simulation, and output

    Attributes:
        board
        players_in_order
        players_by_name
        pieces_in_order
        pieces_by_id
    """

    def __init__(self, rows: int, cols: int):
        self.board = Board(rows, cols)
        self.players_in_order: List[Player] = []
        self.players_by_name: Dict[str, Player] = {}
        self.pieces_in_order: List[Piece] = []    
        self.pieces_by_id: Dict[str, Piece] = {}


    def add_player(self, name: str) -> None:
        """Register a player"""
        p = Player(name)
        self.players_in_order.append(p)
        self.players_by_name[name] = p

    def add_piece(self, player_name: str, pid: str, r: int, c: int) -> None:
        """Register a piece and place it"""
        owner = self.players_by_name[player_name]
        piece = Piece(owner, pid, r, c)
        self.pieces_in_order.append(piece)
        self.pieces_by_id[pid] = piece
        self.board.place_piece(piece)

    def add_treasure(self, r: int, c: int, kind: str, amount: int) -> None:
        """Place a treasure on the board."""
        self.board.place_treasure(r, c, Treasure(kind, amount))


    def do_move(self, pid: str, direction: str, dist: int) -> None:
        """
        Validate and execute a move if valid; otherwise forfeit the turn.
        """
        piece = self.pieces_by_id[pid]
        if not piece.on_board():
            return  

        dr, dc = DIRS[direction]
        sr, sc = piece.pos()
        tr, tc = sr + dr * dist, sc + dc * dist 

        # Destination in bounds
        if not self.board.in_bounds(tr, tc):
            return 

        # Path empty
        r, c = sr, sc
        for _ in range(dist - 1):
            r += dr
            c += dc
            if self.board.has_piece(r, c) or self.board.has_treasure(r, c):
                return  

        # Check Destination 
        dest_piece = self.board.pieces_at.get((tr, tc))
        dest_treasure = self.board.treasures_at.get((tr, tc))

        # cannot push own piece
        if dest_piece is not None and dest_piece.owner is piece.owner:
            return

        # If pushing, validate landing cell
        pushed: Optional[Piece] = None
        pushed_landing: Optional[Tuple[int, int]] = None
        pushes_off_board = False

        if dest_piece is not None:
            pushed = dest_piece
            lr, lc = dest_piece.pos()
            lr += dr * dist
            lc += dc * dist
            if not self.board.in_bounds(lr, lc):
                pushes_off_board = True
            else:
                if self.board.has_piece(lr, lc) or self.board.has_treasure(lr, lc):
                    return  
                pushed_landing = (lr, lc)

        # Execute move

        # Capture treasure
        if dest_treasure is not None and pushed is None:
            piece.owner.add_treasure(self.board.take_treasure(tr, tc))

        # Move
        self.board.move_piece_to(piece, tr, tc)

        # push
        if pushed is not None:
            if pushes_off_board:
                self.board.remove_piece(pushed)
                stolen = pushed.owner.steal_lowest()
                if stolen is not None:
                    piece.owner.add_treasure(stolen)
            else:
                lr, lc = pushed_landing
                self.board.pieces_at.pop((pushed.r, pushed.c), None)
                pushed.set_pos(lr, lc)
                self.board.pieces_at[(lr, lc)] = pushed

    def print_results(self) -> None:
        """
        Print in the format required.
        """
        for p in self.pieces_in_order:
            if p.on_board():
                r, c = p.pos()
                print(f"PIECE {p.id} {r} {c}")
            else:
                print(f"PIECE {p.id} X X")

        for pl in self.players_in_order:
            print(f"PLAYER {pl.name} {pl.score()}")


def parse_and_run(filename: str) -> None:
    """
    Parse the game file and run the simulation, printing the results.
    """
    with open(filename, "r") as f:
        first = f.readline().strip()
        r_str, c_str = first.split()
        rows, cols = int(r_str), int(c_str)
        game = Game(rows, cols)

        lines = [ln.strip() for ln in f if ln.strip()]
        i = 0

        while i < len(lines) and lines[i].startswith("PLAYER "):
            _, name = lines[i].split()
            game.add_player(name)
            i += 1

        while i < len(lines) and lines[i].startswith("PIECE "):
            parts = lines[i].split()
            _, player_name, pid, r, c = parts
            game.add_piece(player_name, pid, int(r), int(c))
            i += 1

        while i < len(lines) and lines[i].startswith("TREASURE "):
            parts = lines[i].split()
            _, r, c, kind, amount = parts
            game.add_treasure(int(r), int(c), kind, int(amount))
            i += 1

        while i < len(lines) and lines[i].startswith("MOVE "):
            _, pid, direction, dist = lines[i].split()
            game.do_move(pid, direction, int(dist))
            i += 1

    game.print_results()


def main() -> None:
    parse_and_run(sys.argv[1])


if __name__ == "__main__":
    main()
