#include <criterion/criterion.h>

#include "symtable.h"

#define SUITE_NAME symtable

// Initializes a root symbol table, and frees it.

// Initializes a root symbol table with two child symbol tables, frees them.

// Initializes a root symbol table, with multiple child node tables that also have multiple child tables, then frees the
// whole tree.

// Searches for a symbol in an empty table locally.

// Searches for a symbol in an empty child table and its empty parents.

// Adds a symbol.

// Adds a symbol with the same identifier to the same symtable node twice.

// Adds a symbol. Then searches for it locally.

// Adds a symbol to the parent node. Then searches for it from the child table with parent traversal.

// Adds two symbols with the same identifier to a parent and its child. Then searches for it in the child locally.

// Adds two symbols with the same identifier to a parent and its child. Then searches for it in the child with parent
// traversal.

// Adds two symbols with the same identifier to a parent and its child. The child also has a child, which has no
// symbols. Searches for the identifier in the leaf.

// Adds symbols with the same identifier to multiple siblings. Then searches for it locally in one of them.

// Adds symbols with the same identifier to multiple siblings. Then searches for it with parent traversal in a child of
// one of them.

// Searches for a missing symbol in a table containing other symbols.

// Searches for a symbol present in a parent and not present in a child in the child locally.

// Searches for a symbol present in a child and not present in a parent in the parent locally.

// Adds a param to a symbol with no params.

// Adds a param to a symbol with a param.
