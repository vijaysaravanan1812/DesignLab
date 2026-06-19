import random
import numpy as np
import torch
import torch.nn as nn
import torch.optim as optim
from collections import deque
import os
import matplotlib.pyplot as plt
import time

# ----------------------- Grid Environment -----------------------
class GridEnv:
    def __init__(self, size=10, multiple_dirt=True, num_dirt=3):
        self.size = size
        self.num_dirt = num_dirt
        self.reset()

    def reset(self):
        self.agent_pos = [0, 0]
        self.dirt_pos = set()
        while len(self.dirt_pos) < self.num_dirt:
            pos = (random.randint(0, self.size - 1), random.randint(0, self.size - 1))
            if pos != tuple(self.agent_pos):
                self.dirt_pos.add(pos)
        return self._get_state()

    def _get_state(self):
        state = [
            self.agent_pos[0] / self.size,
            self.agent_pos[1] / self.size
        ]

        dirt_features = []
        for dx, dy in self.dirt_pos:
            dirt_features.extend([
                (dx - self.agent_pos[0]) / self.size,
                (dy - self.agent_pos[1]) / self.size
            ])

        while len(dirt_features) < 6:
            dirt_features.extend([-1.0, -1.0])

        return np.array(state + dirt_features[:6], dtype=np.float32)

    def step(self, action):
        x, y = self.agent_pos
        reward = -0.01
        done = False

        if action == 0: x = max(0, x - 1)
        elif action == 1: x = min(self.size - 1, x + 1)
        elif action == 2: y = max(0, y - 1)
        elif action == 3: y = min(self.size - 1, y + 1)
        elif action == 4:
            if tuple(self.agent_pos) in self.dirt_pos:
                self.dirt_pos.remove(tuple(self.agent_pos))
                reward = 20
                if not self.dirt_pos:
                    done = True
            else:
                reward = -1.0

        self.agent_pos = [x, y]
        return self._get_state(), reward, done, {}

# ----------------------- DQN Network -----------------------
class DQN(nn.Module):
    def __init__(self, input_dim, output_dim):
        super(DQN, self).__init__()
        self.net = nn.Sequential(
            nn.Linear(input_dim, 256),
            nn.LayerNorm(256),
            nn.ReLU(),
            nn.Linear(256, 128),
            nn.LayerNorm(128),
            nn.ReLU(),
            nn.Linear(128, output_dim)
        )

    def forward(self, x):
        return self.net(x)

# ----------------------- Training Progress Plot -----------------------
def plot_training_progress(rewards, epsilon_log, lr_log):
    plt.figure(figsize=(18, 6))

    plt.subplot(1, 3, 1)
    plt.plot(rewards, label='Episode Reward', alpha=0.5)
    if len(rewards) >= 100:
        smoothed = [sum(rewards[i:i + 100]) / 100 for i in range(len(rewards) - 99)]
        plt.plot(range(99, len(rewards)), smoothed, label='100-ep avg')
    plt.title("Episode Rewards")
    plt.xlabel("Episode")
    plt.ylabel("Reward")
    plt.legend()

    plt.subplot(1, 3, 2)
    plt.plot(epsilon_log)
    plt.title("Epsilon Decay")
    plt.xlabel("Episode")
    plt.ylabel("Epsilon")

    plt.subplot(1, 3, 3)
    plt.plot(lr_log)
    plt.title("Learning Rate Schedule")
    plt.xlabel("Episode")
    plt.ylabel("Learning Rate")

    plt.tight_layout()
    plt.savefig("training_progress.png")
    plt.close()

# ----------------------- DQN Trainer -----------------------
class DQNTrainer:
    def __init__(self, env, params):
        self.env = env
        self.params = params
        self.input_dim = 8
        self.output_dim = 5

        self.model = DQN(self.input_dim, self.output_dim)
        self.target_net = DQN(self.input_dim, self.output_dim)
        self._sync_networks()

        self.optimizer = optim.AdamW(self.model.parameters(), lr=0.0005, weight_decay=1e-5)
        self.memory = deque(maxlen=100000)
        self.loss_fn = nn.SmoothL1Loss()

        self.episode_rewards = []
        self.losses = []
        self.epsilon_log = []
        self.lr_log = []

    def _sync_networks(self):
        self.target_net.load_state_dict(self.model.state_dict())

    def train(self):
        epsilon = self.params['epsilon_start']
        frame_idx = 0
        best_reward = -np.inf
        max_steps_per_episode = 200
        start_time = time.time()

        for episode in range(1, self.params['episodes'] + 1):
            state = self.env.reset()
            episode_reward = 0
            done = False
            steps = 0

            while not done and steps < max_steps_per_episode:
                frame_idx += 1
                steps += 1

                epsilon = self.params['epsilon_final'] + \
                          (self.params['epsilon_start'] - self.params['epsilon_final']) * \
                          np.exp(-frame_idx / self.params['epsilon_decay'])

                if random.random() < epsilon:
                    action = random.randint(0, self.output_dim - 1)
                else:
                    with torch.no_grad():
                        q_values = self.model(torch.FloatTensor(state))
                        action = q_values.argmax().item()

                next_state, reward, done, _ = self.env.step(action)
                self.memory.append((state, action, reward, next_state, done))
                state = next_state
                episode_reward += reward

                if len(self.memory) >= self.params['batch_size']:
                    self._replay()

                if frame_idx % self.params['target_update'] == 0:
                    self._sync_networks()

            self.episode_rewards.append(episode_reward)
            self.epsilon_log.append(epsilon)
            self.lr_log.append(self.optimizer.param_groups[0]['lr'])

            if episode_reward > best_reward:
                best_reward = episode_reward
                self._save_model("best_dqn.pth")

            if episode % 10 == 0:
                avg_reward = np.mean(self.episode_rewards[-10:])
                elapsed = time.time() - start_time
                print(f"{elapsed:.1f}s\tEp {episode:4d}/{self.params['episodes']} | "
                      f"Reward: {episode_reward:6.1f} | Avg: {avg_reward:6.1f} | "
                      f"ε: {epsilon:.3f} | Frames: {frame_idx}")

            if episode % 100 == 0:
                self._save_model(f"dqn_ep{episode}.pth")
                self._plot_progress()

        self._save_model("final_dqn.pth")
        self._plot_progress()
        return self.model

    def _replay(self):
        batch = random.sample(self.memory, self.params['batch_size'])
        states, actions, rewards, next_states, dones = zip(*batch)

        states = torch.FloatTensor(np.stack(states))
        next_states = torch.FloatTensor(np.stack(next_states))
        actions = torch.LongTensor(actions)
        rewards = torch.FloatTensor(rewards)
        dones = torch.FloatTensor(dones)

        current_q = self.model(states).gather(1, actions.unsqueeze(1)).squeeze()

        with torch.no_grad():
            next_actions = self.model(next_states).max(1)[1]
            next_q = self.target_net(next_states).gather(1, next_actions.unsqueeze(1)).squeeze()
            target_q = rewards + (1 - dones) * self.params['gamma'] * next_q

        loss = self.loss_fn(current_q, target_q)
        self.losses.append(loss.item())

        self.optimizer.zero_grad()
        loss.backward()
        nn.utils.clip_grad_norm_(self.model.parameters(), 5.0)
        self.optimizer.step()

    def _save_model(self, path):
        torch.save(self.model.state_dict(), path)

    def _plot_progress(self):
        plot_training_progress(self.episode_rewards, self.epsilon_log, self.lr_log)

# ----------------------- Main Execution -----------------------
if __name__ == '__main__':
    env = GridEnv(size=10, num_dirt=3)

    params = {
        'episodes': 5000,
        'batch_size': 256,
        'gamma': 0.995,
        'epsilon_start': 1.0,
        'epsilon_final': 0.01,
        'epsilon_decay': 100000,
        'target_update': 1000
    }

    trainer = DQNTrainer(env, params)
    model = trainer.train()
    print("Training completed successfully!")
