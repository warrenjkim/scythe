list of TODOs roughly scoped in order

# PoC

ideally this is the "easy" part:

- extensible, native schema layout
- type system
- iterator interface
- batch interface
- simple scan -> filter -> projection
- sql parser + ast generator
- transforming logical sql ast to physical plan
- function call support
- cte support

# Query Optimizations

ideally this is the "fun" part (no particular order):

- plan rewriting
- predicate pushdowns
- projection folding
- predicate ranking
- simd related stuff
- specialized join algorithms
