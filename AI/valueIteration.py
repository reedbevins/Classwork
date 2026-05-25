
import numpy as np


CARD_VALUES  = [2, 3, 4, 5]
CARD_PROB    = 1 / len(CARD_VALUES)          
BUST_THRESHOLD = 9                           
MAX_SCORE    = BUST_THRESHOLD - 1            
STATES       = [0,2,3,4,5,6,7,8]    
ACTIONS      = ['DRAW', 'STOP']
GAMMA        = 1.0                            
THETA        = 1e-10                          

# (probability, next_state, reward)
def transitions_and_rewards(state, action):
    
    if action == 'STOP':
        return [(1.0, None, state)]   

    else:  
        outcomes = []
        for card in CARD_VALUES:
            new_score = state + card
            if new_score >= BUST_THRESHOLD:
                outcomes.append((CARD_PROB, None, 0))   
            else:
                outcomes.append((CARD_PROB, new_score, 0))  
        return outcomes



def value_iteration():
    V = {s: 0.0 for s in STATES}

    iteration = 0
    history = []   

    while True:
        delta = 0.0
        V_new = {}

        for s in STATES:
            action_values = {}

            for action in ACTIONS:
                q = 0.0
                for (prob, next_s, reward) in transitions_and_rewards(s, action):
                    if next_s is None:
                      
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


def policy_evaluation(policy, theta=THETA):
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


def policy_improvement(V):
    
    new_policy = {}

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


def policy_iteration():
    policy = {s: 'STOP' for s in STATES}

    pi_iters = 0
    eval_log = []

    while True:
        V, sweeps = policy_evaluation(policy)
        eval_log.append((pi_iters, sweeps))

        new_policy = policy_improvement(V)
        pi_iters += 1

        if new_policy == policy:
            break
        policy = new_policy

    return V, policy, pi_iters, eval_log