# Algorithm Explanation — ZipX Huffman Coding

## What is Huffman Coding?

Huffman coding is a **lossless data compression** algorithm invented by David A. Huffman in 1952. It assigns shorter binary codes to more frequently occurring characters and longer codes to rarer ones, reducing the total number of bits needed to represent the original data.

It is the entropy-coding heart of many real-world formats: **ZIP**, **gzip**, **DEFLATE**, **PNG**, **JPEG** (part of), and **MP3**.

---

## Step-by-Step Walkthrough

### Input
```
Text: "aabbbcccc"
Length: 9 characters × 8 bits/char = 72 bits (uncompressed)
```

---

### Step 1 — Frequency Analysis  `O(N)`

Scan the input once, counting how many times each character appears.

```
Character  │  Count  │  Probability
───────────┼─────────┼─────────────
    a      │    2    │   2/9 = 22%
    b      │    3    │   3/9 = 33%
    c      │    4    │   4/9 = 44%
```

**Implementation:** `FrequencyAnalyzer::analyzeText()` uses `std::unordered_map<char, int>` for O(1) amortised lookups.

---

### Step 2 — Min-Heap Priority Queue  `O(K log K)`

Insert all symbols as **leaf nodes** into a min-heap. The node with the *lowest frequency* is always at the top.

```
Initial Min-Heap:
  Top ──► [a:2] ──► [b:3] ──► [c:4]
```

**Implementation:** `PriorityQueueManager` wraps `std::priority_queue` with a custom comparator.

---

### Step 3 — Huffman Tree Construction  `O(K log K)`

Repeatedly pop the two smallest nodes, combine them into an **internal parent node** (sum of frequencies), and push the parent back.

```
Iteration 1:
  Pop a:2 (smallest), pop b:3 (second smallest)
  Create parent ab:5  (left=a, right=b)
  Push ab:5 back
  Heap: [c:4] → [ab:5]

Iteration 2:
  Pop c:4 (smallest), pop ab:5 (second smallest)
  Create root abc:9  (left=c, right=ab)
  Heap: [root:9]  ← only one node remains → DONE
```

**Resulting Tree:**
```
              [root:9]
             /         \
          [c:4]       [ab:5]
                      /     \
                   [a:2]   [b:3]
```

**Implementation:** `HuffmanTree::buildFromFrequencies()`

**Edge Cases handled:**
- **Empty input** → no tree built; empty archive header written
- **Single unique character** → root wraps a single leaf with both children pointing to it; code assigned `"0"`

---

### Step 4 — Binary Code Generation (DFS)  `O(K)`

Traverse the tree via **Depth-First Search (DFS)**:
- Go **left** → append `'0'` to the current code
- Go **right** → append `'1'` to the current code  
- Reach a **leaf** → record the accumulated code for that character

```
DFS traversal:
  root → left  → leaf c   →  code: "0"
  root → right → left  → leaf a  →  code: "10"
  root → right → right → leaf b  →  code: "11"

Code Table:
  c → 0   (1 bit)
  a → 10  (2 bits)
  b → 11  (2 bits)
```

**Key property:** Huffman codes are **prefix-free** — no code is a prefix of any other. This allows unambiguous decoding without delimiters.

**Implementation:** `HuffmanTree::generateCodesDFS()` (recursive)

---

### Step 5 — Encoding  `O(N)`

Replace every character in the original file with its Huffman code:

```
Original:  a  a  b  b  b  c  c  c  c
Codes:    10 10 11 11 11  0  0  0  0
Bitstream: 1010111111 0000
           ────────────────
           14 bits total  (vs 72 bits uncompressed)
           Savings: (72 - 14) / 72 = 80.6%
```

**Implementation:** `BitWriter::writeBitString()` packs bits MSB-first into bytes.

---

### Step 6 — Archive Header

The `.zipx` file begins with a structured binary header that allows the decompressor to reconstruct the Huffman tree without any additional file:

```
[4 bytes]  Magic: 'Z' 'P' 'X' '1'
[8 bytes]  Original character count (uint64)
[2 bytes]  Unique symbol count K (uint16)
[K × 9 bytes]  Symbol table:
               [1 byte]  character
               [8 bytes] frequency (uint64)
[variable] Huffman-encoded payload
```

---

### Step 7 — Decoding  `O(N · L)`

At decompression time:
1. Read and verify the magic signature
2. Deserialise the header → reconstruct the exact same Huffman tree
3. Read bits one at a time, traverse the tree:
   - `0` → go left
   - `1` → go right
   - Leaf reached → emit character, reset to root
4. Stop after exactly `originalCharCount` characters

**Zero-padding immunity:** `BitWriter::flush()` zero-pads the last byte. The decoder stops at the exact character count, so trailing zero bits never produce spurious characters.

---

## Why Huffman Coding is Optimal (Information Theory)

For a source with symbol probabilities p₁, p₂, …, pₖ, the **Shannon Entropy** gives the theoretical minimum average bits per symbol:

```
H(X) = − Σᵢ pᵢ · log₂(pᵢ)   bits/symbol
```

Huffman coding achieves an average code length `L̄` satisfying:

```
H(X) ≤ L̄ < H(X) + 1
```

Meaning Huffman coding is within **1 bit per symbol** of the theoretical optimum — making it essentially unbeatable for a symbol-by-symbol entropy coder.

---

## Prefix-Free Proof

**Claim:** No Huffman code is a prefix of any other.

**Proof sketch:** In a Huffman tree, characters are always at **leaf nodes**. A code is a prefix of another if and only if one character's leaf is an **ancestor** of another's — which is impossible since ancestors are always internal (non-leaf) nodes. ∎

---

## Determinism

ZipX sorts the input frequency map by character byte value before inserting into the priority queue. This ensures that when two nodes have equal frequencies, the one with the smaller character byte is chosen first, producing **identical trees** for identical inputs across all platforms and runs.
