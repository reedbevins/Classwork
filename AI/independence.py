
from collections import defaultdict, deque


class DAG:
   
    def __init__(self):
        self.nodes    = set()
        self.parents  = defaultdict(set)   # node -> {parents}
        self.children = defaultdict(set)   # node -> {children}

    def add_node(self, node):
        self.nodes.add(node)

    def add_edge(self, parent, child):
        self.add_node(parent)
        self.add_node(child)
        self.parents[child].add(parent)
        self.children[parent].add(child)

    def get_ancestors(self, nodes):
        ancestors = set(nodes)
        queue = deque(nodes)
        while queue:
            n = queue.popleft()
            for p in self.parents[n]:
                if p not in ancestors:
                    ancestors.add(p)
                    queue.append(p)
        return ancestors

    def __repr__(self):
        edges = []
        for child, parents in self.parents.items():
            for p in parents:
                edges.append(f"{p}→{child}")
        return f"DAG(nodes={sorted(self.nodes)}, edges={sorted(edges)})"


def d_separated(dag: DAG, x, y, z=None):
   
    if z is None:
        z = set()
    else:
        z = set(z)

    
    z_ancestors = dag.get_ancestors(z)

    # BFS
    visited = set()
    queue   = deque()

    
    queue.append((x, "up"))
    queue.append((x, "down"))

    while queue:
        node, direction = queue.popleft()
        if (node, direction) in visited:
            continue
        visited.add((node, direction))

        if node == y:
            return False  # path found --> NOT independent

        if direction == "up":
            if node not in z:
                for parent in dag.parents[node]:
                    queue.append((parent, "up"))
                for child in dag.children[node]:
                    queue.append((child, "down"))

        else:  
            if node not in z:
                for child in dag.children[node]:
                    queue.append((child, "down"))
            if node in z_ancestors:
                for parent in dag.parents[node]:
                    queue.append((parent, "up"))

    return True  # No active path found --> INDEPENDENT


def check_independence(dag: DAG, x, y, given=None):
    
    if given is None:
        given = []
        
    isIndependent = d_separated(dag, x, y, given)
    given_str = f" | {{{', '.join(str(v) for v in given)}}}" if given else ""
    status    = "INDEPENDENT" if isIndependent else "DEPENDENT"
    explanation = (
        f"  Nodes {x} ⊥ {y}{given_str}  →  {status}\n"
        f"  (d-{'separated' if isIndependent else 'connected'})"
    )
    return isIndependent, explanation



def print_output(test, results, dag):
    for x, y, z, expected in test:
        sep, expl = check_independence(dag, x, y, z)
        actual = "INDEPENDENT" if sep else "DEPENDENT"
        print(f"\n  Expected: {expected}")
        print(expl)
        results.append((x, y, z, expected, actual))

def run_all_tests():
    results = []

    # Structure 1
    # R → T ← B,  T → T'
    # Expected:
    #   R ⊥ B            → INDEPENDENT  
    #   R ⊥ B | {T'}     → DEPENDENT
    print("=" * 60)
    print("STRUCTURE 1:  R→T←B,  T→T'")
    print("=" * 60)
    g1 = DAG()
    for e in [("R","T"), ("B","T"), ("T","T'")]:
        g1.add_edge(*e)

    tests1 = [
        ("R", "B", [],    "INDEPENDENT"),
        ("R", "B", ["T'"],"DEPENDENT"),
    ]
    print_output(tests1,results,g1)

    # Structure 2
    # L→R→D,  R→T←B,  T→T'
    # Expected:
    #   L ⊥ T' | {T}    → INDEPENDENT
    #   L ⊥ B           → INDEPENDENT
    #   L ⊥ B  | {T}    → DEPENDENT
    print("\n" + "=" * 60)
    print("STRUCTURE 2:  L→R→D,  R→T←B,  T→T'")
    print("=" * 60)
    g2 = DAG()
    for e in [("L","R"), ("R","D"), ("R","T"), ("B","T"), ("T","T'")]:
        g2.add_edge(*e)

    tests2 = [
        ("L", "T'", ["T"], "INDEPENDENT"),
        ("L", "B",  [],    "INDEPENDENT"),
        ("L", "B",  ["T"], "DEPENDENT"),
    ]
    print_output(tests2,results,g2)

    # Structure 3
    # R→T,  R→D,  T→S,  D→S
    # Expected:
    #   T ⊥ D           → DEPENDENT   
    #   T ⊥ D | {R}     → INDEPENDENT 
    print("\n" + "=" * 60)
    print("STRUCTURE 3:  R→T,  R→D,  T→S,  D→S")
    print("=" * 60)
    g3 = DAG()
    for e in [("R","T"), ("R","D"), ("T","S"), ("D","S")]:
        g3.add_edge(*e)

    tests3 = [
        ("T", "D", [],    "DEPENDENT"),
        ("T", "D", ["R"], "INDEPENDENT"),
    ]
    print_output(tests3,results,g3)

    # Summary
    print("\n" + "=" * 60)
    passed = sum(1 for r in results if r[0] == "✓")
    print(f"SUMMARY:  {passed}/{len(results)} tests passed")
    print("=" * 60)


if __name__ == "__main__":
    run_all_tests()