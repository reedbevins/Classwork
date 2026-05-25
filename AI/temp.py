"""
Expanded MicroBlackJack MDP — Value Iteration & Policy Iteration
================================================================
Rules:
  - Cards drawn have values: 2, 3, 4, or 5 (each with probability 1/4)
  - Player starts with score = 0, draws cards one at a time
  - At each step the player can:
      HIT  : draw another card
      STICK: stop and collect utility = current score
  - If score reaches 9 or higher after a draw → game ends with utility = 0
  - Goal: find the optimal policy via Value Iteration AND Policy Iteration

States  : integers 0 – 8  (scores 0..8 are "alive"; ≥9 is terminal = 0)
Actions : {HIT, STICK}
Discount: γ = 1 (undiscounted, episodic)

Policy Iteration algorithm:
  1. Initialise an arbitrary policy π (e.g. always STICK)
  2. Policy Evaluation  – solve V^π by iterating the Bellman expectation
                          equation until convergence (inner loop, threshold θ)
  3. Policy Improvement – for every state greedily update π using V^π
  4. Repeat 2-3 until the policy is stable (no action changes)
"""

import numpy as np

# ── Constants ────────────────────────────────────────────────────────────────
CARD_VALUES  = [2, 3, 4, 5, 6]
CARD_PROB    = 1 / len(CARD_VALUES)          # 0.25 each
BUST_THRESHOLD = 9                            # score ≥ 9 → utility = 0
MAX_SCORE    = BUST_THRESHOLD - 1             # highest live state = 8
STATES       = [0,2,3,4,5,6,7,8]    # [0, 1, 2, ..., 8]
ACTIONS      = ['HIT', 'STICK']
GAMMA        = 1.0                            # undiscounted episodic MDP
THETA        = 1e-10                          # convergence threshold


# ── Reward / transition model ─────────────────────────────────────────────────
def transitions_and_rewards(state, action):
    """
    Returns list of (probability, next_state, reward) tuples.

    STICK : deterministic → terminal, reward = current score
    HIT   : stochastic   → new_score = state + card
              if new_score >= 9 : terminal, reward = 0
              else              : live state new_score, reward = 0
                                  (reward collected only on STICK)
    """
    if action == 'STICK':
        # Collect the score and end the game
        return [(1.0, None, state)]   # None = terminal

    else:  # HIT
        outcomes = []
        for card in CARD_VALUES:
            new_score = state + card
            if new_score >= BUST_THRESHOLD:
                outcomes.append((CARD_PROB, None, 0))   # bust → terminal, reward 0
            else:
                outcomes.append((CARD_PROB, new_score, 0))  # still live, reward 0
        return outcomes


# ── Value Iteration ───────────────────────────────────────────────────────────
def value_iteration():
    # Initialise V(s) = 0 for all live states
    V = {s: 0.0 for s in STATES}

    iteration = 0
    history = []   # track max delta per iteration

    while True:
        delta = 0.0
        V_new = {}

        for s in STATES:
            action_values = {}

            for action in ACTIONS:
                q = 0.0
                for (prob, next_s, reward) in transitions_and_rewards(s, action):
                    if next_s is None:
                        # Terminal state: V(terminal) = 0
                        q += prob * (reward + GAMMA * 0.0)
                    else:
                        q += prob * (reward + GAMMA * V[next_s])
                action_values[action] = q

            V_new[s] = max(action_values.values())
            delta = max(delta, abs(V_new[s] - V[s]))

        V = V_new
        iteration += 1
        history.append(delta)

        if delta < THETA:
            break

    return V, iteration, history


# ── Extract optimal policy ────────────────────────────────────────────────────
def extract_policy(V):
    policy = {}
    for s in STATES:
        action_values = {}
        for action in ACTIONS:
            q = 0.0
            for (prob, next_s, reward) in transitions_and_rewards(s, action):
                v_next = 0.0 if next_s is None else V[next_s]
                q += prob * (reward + GAMMA * v_next)
            action_values[action] = q
        policy[s] = max(action_values, key=action_values.get)
    return policy


# ── Q-value table ─────────────────────────────────────────────────────────────
def compute_q_table(V):
    Q = {}
    for s in STATES:
        Q[s] = {}
        for action in ACTIONS:
            q = 0.0
            for (prob, next_s, reward) in transitions_and_rewards(s, action):
                v_next = 0.0 if next_s is None else V[next_s]
                q += prob * (reward + GAMMA * v_next)
            Q[s][action] = q
    return Q


# ── Policy Evaluation (inner loop of Policy Iteration) ───────────────────────
def policy_evaluation(policy, theta=THETA):
    """
    Given a fixed policy π, compute V^π by iterating the Bellman
    expectation equation until the value function changes by less than θ.

    Returns V^π and the number of evaluation sweeps performed.
    """
    V = {s: 0.0 for s in STATES}
    sweeps = 0

    while True:
        delta = 0.0
        for s in STATES:
            action = policy[s]
            v_new = 0.0
            for (prob, next_s, reward) in transitions_and_rewards(s, action):
                v_next = 0.0 if next_s is None else V[next_s]
                v_new += prob * (reward + GAMMA * v_next)
            delta = max(delta, abs(v_new - V[s]))
            V[s] = v_new
        sweeps += 1
        if delta < theta:
            break

    return V, sweeps


# ── Policy Improvement ────────────────────────────────────────────────────────
def policy_improvement(V):
    """
    Given V^π, return a greedily improved policy π' and whether it changed.
    """
    new_policy = {}
    policy_stable = True

    for s in STATES:
        action_values = {}
        for action in ACTIONS:
            q = 0.0
            for (prob, next_s, reward) in transitions_and_rewards(s, action):
                v_next = 0.0 if next_s is None else V[next_s]
                q += prob * (reward + GAMMA * v_next)
            action_values[action] = q
        best_action = max(action_values, key=action_values.get)
        new_policy[s] = best_action

    return new_policy


# ── Policy Iteration ──────────────────────────────────────────────────────────
def policy_iteration():
    """
    Full Policy Iteration loop:
      1. Start with an arbitrary policy (always STICK)
      2. Evaluate the current policy  → V^π
      3. Improve greedily             → π'
      4. Repeat until π' == π  (policy stable)

    Returns:
      V        – optimal value function
      policy   – optimal policy
      pi_iters – number of policy improvement rounds
      eval_log – list of (pi_iter, eval_sweeps) for diagnostics
    """
    # Step 1 — initialise with a simple policy: always STICK
    policy = {s: 'STICK' for s in STATES}

    pi_iters = 0
    eval_log = []

    while True:
        # Step 2 — Policy Evaluation
        V, sweeps = policy_evaluation(policy)
        eval_log.append((pi_iters, sweeps))

        # Step 3 — Policy Improvement
        new_policy = policy_improvement(V)
        pi_iters += 1

        # Step 4 — Check stability
        if new_policy == policy:
            break
        policy = new_policy

    return V, policy, pi_iters, eval_log


# ── Pretty printing ───────────────────────────────────────────────────────────
def print_results(V, policy, Q, iterations, label="VALUE ITERATION"):
    sep = "─" * 60

    print("\n" + sep)
    print(f"  EXPANDED MICRO-BLACKJACK — {label}")
    print("  Cards: {2,3,4,5}  each p=0.25  |  Bust threshold: ≥9")
    print(sep)

    print(f"\n  Converged in {iterations} iterations\n")

    print(f"  {'State':>6}  {'V*(s)':>8}  {'Q*(HIT)':>10}  {'Q*(STICK)':>10}  {'Policy':>8}")
    print("  " + "─" * 50)
    for s in STATES:
        v    = V[s]
        qhit = Q[s]['HIT']
        qstk = Q[s]['STICK']
        pol  = policy[s]
        marker = " ◀" if pol == 'HIT' else ""
        print(f"  {s:>6}  {v:>8.4f}  {qhit:>10.4f}  {qstk:>10.4f}  {pol:>8}{marker}")

    print("\n" + sep)
    print("  OPTIMAL POLICY SUMMARY")
    print(sep)
    hit_states   = [s for s in STATES if policy[s] == 'HIT']
    stick_states = [s for s in STATES if policy[s] == 'STICK']
    print(f"\n  HIT  when score ∈ {hit_states}")
    print(f"  STICK when score ∈ {stick_states}")

    print("\n" + sep)
    print("  INTERPRETATION")
    print(sep)
    threshold = min(stick_states) if stick_states else "N/A"
    print(f"\n  The agent should HIT until score ≥ {threshold}, then STICK.")
    print(f"  At score {threshold}, sticking yields utility = {threshold}")
    print(f"  vs. hitting which risks going bust (≥9 → utility 0).\n")
    print(sep + "\n")


def print_pi_results(V_pi, policy_pi, pi_iters, eval_log):
    """Print Policy Iteration specific diagnostics."""
    sep = "─" * 60
    Q_pi = compute_q_table(V_pi)
    print_results(V_pi, policy_pi, Q_pi, pi_iters, label="POLICY ITERATION")

    print(sep)
    print("  POLICY ITERATION — EVALUATION LOG")
    print(sep)
    print(f"\n  {'PI round':>9}  {'Eval sweeps':>12}")
    print("  " + "─" * 25)
    for (pi_round, sweeps) in eval_log:
        print(f"  {pi_round:>9}  {sweeps:>12}")
    total_sweeps = sum(s for _, s in eval_log)
    print(f"\n  Total inner evaluation sweeps: {total_sweeps}\n")
    print(sep + "\n")


def print_comparison(V_vi, policy_vi, vi_iters, V_pi, policy_pi, pi_iters, eval_log):
    """Side-by-side comparison of both algorithms."""
    sep = "─" * 60
    total_pi_sweeps = sum(s for _, s in eval_log)

    print("\n" + sep)
    print("  COMPARISON: VALUE ITERATION vs POLICY ITERATION")
    print(sep)
    print(f"\n  {'':30}  {'Val. Iter':>12}  {'Pol. Iter':>12}")
    print("  " + "─" * 58)
    print(f"  {'Outer iterations':30}  {vi_iters:>12}  {pi_iters:>12}")
    print(f"  {'Total Bellman sweeps':30}  {vi_iters:>12}  {total_pi_sweeps:>12}")
    print(f"  {'Policies match?':30}  {'—':>12}  {str(policy_vi == policy_pi):>12}")

    print(f"\n  {'State':>6}  {'V*(VI)':>8}  {'π*(VI)':>8}  {'V*(PI)':>8}  {'π*(PI)':>8}  {'Match?':>7}")
    print("  " + "─" * 52)
    for s in STATES:
        match_v = "✓" if abs(V_vi[s] - V_pi[s]) < 1e-6 else "✗"
        match_p = "✓" if policy_vi[s] == policy_pi[s] else "✗"
        print(f"  {s:>6}  {V_vi[s]:>8.4f}  {policy_vi[s]:>8}  "
              f"{V_pi[s]:>8.4f}  {policy_pi[s]:>8}  {match_v+match_p:>7}")
    print()
    print(sep + "\n")


# ── Simulate one episode following the optimal policy ─────────────────────────
def simulate_episode(policy, seed=42):
    rng = np.random.default_rng(seed)
    score = 0
    trajectory = []

    print("  SIMULATION (following optimal policy)")
    print("  " + "─" * 40)

    while True:
        action = policy[score]
        trajectory.append((score, action))
        print(f"  Score={score:2d}  →  {action}", end="")

        if action == 'STICK':
            print(f"  → Final utility = {score}")
            break

        card = rng.choice(CARD_VALUES)
        new_score = score + card
        print(f"  (drew {card})  →  new score = {new_score}", end="")

        if new_score >= BUST_THRESHOLD:
            print("  BUST! utility = 0")
            break

        score = new_score
        print()

    return trajectory


# ── Main ──────────────────────────────────────────────────────────────────────
if __name__ == "__main__":

    # ── VALUE ITERATION ───────────────────────────────────────────────────────
    V_vi, vi_iters, delta_history = value_iteration()
    policy_vi = extract_policy(V_vi)
    Q_vi      = compute_q_table(V_vi)
    print_results(V_vi, policy_vi, Q_vi, vi_iters, label="VALUE ITERATION")

    print("  CONVERGENCE (Value Iteration)")
    print("  " + "─" * 40)
    print(f"  Iterations to converge: {vi_iters}")
    print(f"  Final max-delta:        {delta_history[-1]:.2e}")
    print(f"  Threshold (θ):          {THETA:.2e}\n")

    # ── POLICY ITERATION ──────────────────────────────────────────────────────
    V_pi, policy_pi, pi_iters, eval_log = policy_iteration()
    print_pi_results(V_pi, policy_pi, pi_iters, eval_log)

    # ── COMPARISON ────────────────────────────────────────────────────────────
    print_comparison(V_vi, policy_vi, vi_iters, V_pi, policy_pi, pi_iters, eval_log)

    # ── SIMULATION (using Policy Iteration result) ────────────────────────────
    print("  SIMULATION (following Policy Iteration optimal policy)")
    simulate_episode(policy_pi, seed=7)
    print()