import random

class SimpleCache:
    def __init__(self, cache_size, block_size, set_size, mapping='set', replacement='LRU'):
        # parameters
        self.cache_size = int(cache_size)
        self.block_size = int(block_size)
        self.set_size = int(set_size)  # associativity (1 = direct-mapped)
        self.mapping = mapping.lower()
        self.replacement = replacement.upper()

        # derived values
        self.num_blocks = self.cache_size // self.block_size
        if self.num_blocks == 0:
            raise ValueError("Cache size must be at least one block.")
        self.num_sets = self.num_blocks // self.set_size
        if self.num_sets == 0:
            raise ValueError("Set size too large for cache size.")
        
        # cache data structure:
        # list of sets, each set is a list of block-dicts: {'tag': int|None, 'data': [bytes]}
        self.sets = [
            [{'tag': None, 'data': [random.randint(0, 255) for _ in range(self.block_size)]}
             for _ in range(self.set_size)]
            for _ in range(self.num_sets)
        ]

        # replacement metadata per set
        # FIFO pointer for each set
        self.fifo_ptr = [0] * self.num_sets
        # LRU order: for each set keep a list of indices, lru at front, mru at end
        self.lru_order = [list(range(self.set_size)) for _ in range(self.num_sets)]
        # (Random needs no metadata)

    def _addr_to_index_tag_offset(self, addr):
        """Compute (set_index, tag, offset) from byte address."""
        addr = int(addr)
        block_num = addr // self.block_size
        set_index = block_num % self.num_sets
        tag = block_num // self.num_sets
        offset = addr % self.block_size
        return set_index, tag, offset

    def _choose_victim(self, set_index):
        """Return the block index (0..set_size-1) to evict in given set."""
        if self.replacement == "RANDOM":
            return random.randrange(self.set_size)
        if self.replacement == "FIFO":
            victim = self.fifo_ptr[set_index]
            self.fifo_ptr[set_index] = (self.fifo_ptr[set_index] + 1) % self.set_size
            return victim
        if self.replacement == "LRU":
            # LRU: the first in lru_order is the least recently used
            victim = self.lru_order[set_index].pop(0)
            # we'll append it later as MRU when we place new block
            return victim
        # default fallback
        return 0

    def _touch_on_hit(self, set_index, block_idx):
        """Update metadata on a cache hit (for LRU)."""
        if self.replacement == "LRU":
            order = self.lru_order[set_index]
            if block_idx in order:
                order.remove(block_idx)
            order.append(block_idx)

    def read(self, addr):
        """Read a byte at addr. Returns (value, is_miss_boolean)."""
        set_index, tag, offset = self._addr_to_index_tag_offset(addr)
        cache_set = self.sets[set_index]

        # Search for tag in set
        for i, block in enumerate(cache_set):
            if block['tag'] == tag:
                # Hit
                self._touch_on_hit(set_index, i)
                return block['data'][offset], False

        # Miss: choose victim and replace
        victim = self._choose_victim(set_index)
        # Place a fresh block with zeros (simulate fetching from memory)
        cache_set[victim] = {'tag': tag, 'data': [0] * self.block_size}

        # For LRU we must mark victim as MRU now
        if self.replacement == "LRU":
            self.lru_order[set_index].append(victim)

        return cache_set[victim]['data'][offset], True

    def write(self, addr, val):
        """Write a byte at addr. Returns is_miss_boolean."""
        set_index, tag, offset = self._addr_to_index_tag_offset(addr)
        cache_set = self.sets[set_index]

        # Search for tag in set
        for i, block in enumerate(cache_set):
            if block['tag'] == tag:
                # Hit: write-in-cache (write-back/write-through not modeled separately)
                block['data'][offset] = int(val) & 0xFF
                self._touch_on_hit(set_index, i)
                return False

        # Miss: allocate a block and write
        victim = self._choose_victim(set_index)
        cache_set[victim] = {'tag': tag, 'data': [0] * self.block_size}
        cache_set[victim]['data'][offset] = int(val) & 0xFF

        if self.replacement == "LRU":
            self.lru_order[set_index].append(victim)

        return True

    def print_bytes(self, addr, n):
        """Print n bytes starting at addr (performs reads so will change cache state)."""
        out = []
        for i in range(int(n)):
            v, miss = self.read(int(addr) + i)
            out.append(v)
        print(out)

    def print_blocks(self, addr, n):
        """Print the raw block dictionaries for n blocks starting from the block containing addr."""
        base_addr = int(addr)
        base_block_start = (base_addr // self.block_size) * self.block_size
        for i in range(int(n)):
            a = base_block_start + i * self.block_size
            set_index, tag, _ = self._addr_to_index_tag_offset(a)
            print(f"Set {set_index}:")
            for j, blk in enumerate(self.sets[set_index]):
                print(f"  Way {j}: tag={blk['tag']}, data={blk['data']}")

def repl_loop():
  
    cache_size = int(input("Cache size: ").strip())
    block_size = int(input("Block size: ").strip())
    mapping = input("Mapping (direct/set): ").strip()
    set_size = int(input("Set size (associativity, 1 for direct): ").strip())
    replacement = input("Replacement (LRU/FIFO/Random): ").strip()

    c = SimpleCache(cache_size, block_size, set_size, mapping, replacement)

    while True:
        try:
            cmd = input().strip().split()
            if not cmd: 
                continue
            op = cmd[0].lower()
            if op == "quit":
                break
            if op == "read" and len(cmd) >= 2:
                val, miss = c.read(int(cmd[1]))
                print(("Miss" if miss else "Hit"), val)
            elif op == "write" and len(cmd) >= 3:
                miss = c.write(int(cmd[1]), int(cmd[2]))
                print("Miss" if miss else "Hit")
            elif op == "print" and len(cmd) >= 3:
                c.print_bytes(int(cmd[1]), int(cmd[2]))
            elif op == "printblock" and len(cmd) >= 3:
                c.print_blocks(int(cmd[1]), int(cmd[2]))
            else:
                print("Unknown or malformed command.")
        except Exception as e:
            print("Error:", e)

if __name__ == "__main__":
    repl_loop()