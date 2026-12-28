#include <bits/stdc++.h>
using namespace std;

int player_amount, day = 0, village_count = 0, werewolf_count = 0, solo_count = 0;
int max_reputation = 0;
const string Roles[] = {"Villager", "Seer", "Werewolf", "Serial Killer", "Medic","Escort","Wolf Seer","Detective","Wolf Shaman","Avenger"};
const int Team[] = {1,1,2,3,1,1,2,1,2,1};
int RoleStorage[] = {16,3,3,1,16,16,1,16,1,16};
vector <int> Accuse(20,0);
const string Blurb[] = {
    "You are a simple citizen with no abilities.",
    "You are a psychic who can tell if one is a werewolf or not.",
    "You are a regular villager who transforms under the full moon.",
    "You are a psychopath who wants everyone in the village to die.",
    "You are a professional paramedic who can heal others.",
    "You can distract a player at night to block their actions.",
    "You are a sorcerer who can reveal one's identity.",
    "You are an investigator who can expose murderers.",
    "You are a magician who can falsify one's identity",
    "You are a vengeful person who kills another when facing death"
};
vector <int> werewolves, vote(20);

// Special death causes
// -1: Died at night
// -2: Escort
// -3: Avenger

random_device rd;
mt19937 gen(rd());
uniform_int_distribution<int> role_distrib(0, 9);

struct Bot {
    int bot_player_role = 0;
    int cause_of_death = 0;
    int reputation = 0;
    int bravery = 0;
    bool SelfReveal = false;
    bool Alive = true;
    bool PreviouslyChecked = false;
    bool WolfPreviouslyChecked = false;
    bool Guarded = false;
    bool Roleblocked = false;
    bool WasRoleblocked = false;
    bool killedSomeone = false;
    bool Enchanted = false;
    int visited = -1;
    set<int> visitors;
    vector<string> dialogue;
    vector<int> reputationAffects = vector<int>(20, 0);
} BotRoles[20];

void Pause(int ms) {
    cout << flush;
    this_thread::sleep_for(chrono::milliseconds(ms));
}

bool Contains(const vector<string>& options, const string& value) {
    return find(options.begin(), options.end(), value) != options.end();
}

string WaitForInput(const vector<string>& options) {
    string input;
    getline(cin, input);
    while (!Contains(options, input)) {
        cout << "INPUT ERROR - TRY AGAIN\n";
        getline(cin, input);
    }
    return input;
}

void ChoosePlayerAmount() {
    cout << "How many players would you like to play against?\n";
    while (!(cin >> player_amount) || player_amount < 3 || player_amount > 15) {
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Please enter a valid number!\n";
            continue;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (player_amount < 3) cout << "Must have at least 4 players including you!\n";
        else cout << "Must have below 16 players including you!\n";
    }
    cout << "You will now play against " << player_amount << " players.\n";
    player_amount++;
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
}

void ChooseRole() {
    auto GetRandomRole = [&]() {
        int role;
        do {
            role = role_distrib(gen);
        } while (RoleStorage[role] <= 0);

        RoleStorage[role]--;
        return role;
    };

    BotRoles[1].bot_player_role = GetRandomRole();
    cout << "\nYour role is: " << Roles[BotRoles[1].bot_player_role] << "\n"
         << Blurb[BotRoles[1].bot_player_role] << "\n\n";

    if (Team[BotRoles[1].bot_player_role] == 2) werewolf_count++;
    else if (Team[BotRoles[1].bot_player_role] == 3) solo_count++;
    else village_count++;

    uniform_int_distribution<int> bravery_chance(0, 10);
    for (int i = 2; i <= player_amount; i++) {
        int role_gen = GetRandomRole();
        BotRoles[i].bot_player_role = role_gen;
        if (Team[role_gen] == 2) werewolf_count++;
        else if (Team[role_gen] == 3) solo_count++;
        else village_count++;
        BotRoles[i].bravery = bravery_chance(gen);
    }
}

void Avenger(int num, int &attacked)
{
    int choose;
    if (num == 1) {
        cout << "At death's door, you decided to take another player down with you!\n";
        cout << "Choose someone to attack (2 - " << player_amount << "):\n";
        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Player " << choose << " was slain by you!\n";
        BotRoles[choose].Alive = false;
        BotRoles[choose].cause_of_death = -3;
        BotRoles[num].killedSomeone = true;
        attacked = choose;
    }
    else {
        int min_rep = INT_MAX, target = -1;
        for (int i = 1; i <= player_amount; i++)
            if (BotRoles[i].reputation < min_rep && i != num && BotRoles[i].cause_of_death != -1) {
                min_rep = BotRoles[i].reputation;
                target = i;
            }
        if (target != -1) {
            BotRoles[target].Alive = false;
            BotRoles[target].cause_of_death = -3;
            attacked = target;
            BotRoles[num].killedSomeone = true;
        }
    }
}

void Escort(int num) {
    int choose;
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1 && !BotRoles[i].WasRoleblocked)
                has_valid = true;
        if (!has_valid) {
            cout << "No valid players to distract tonight.\n";
            return;
        }

        cout << "Choose someone to distract (2 - " << player_amount << "):\n";

        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1 || BotRoles[choose].WasRoleblocked) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose > 1 && choose <= player_amount && BotRoles[choose].WasRoleblocked)
                cout << "That player was previously distracted last night!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (BotRoles[choose].bot_player_role == 3) {
            BotRoles[num].Alive = false;
            BotRoles[num].cause_of_death = -2;
            BotRoles[choose].killedSomeone = true;
        }
        else if (BotRoles[choose].bot_player_role == 5) cout << "Your target is immune to distractions!\n";
        else BotRoles[choose].Roleblocked = true;
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
        cout << "You chose to distract Player " << choose << ".\n";
        return;
    }
    else {
        uniform_int_distribution<int> chance(1, max(1, max_reputation));
        int alive_count = 0, median_rep = numeric_limits<int>::max();

        vector<int> player_order;
        player_order.reserve(player_amount + 1);
        for (int i = 1; i <= player_amount; ++i)
            if (i != num && BotRoles[i].cause_of_death != -1) {
                alive_count++;
                player_order.push_back(i);
            }
        if (player_order.empty()) return;
        shuffle(player_order.begin(), player_order.end(), gen);
        int target_rank = (alive_count - 1) / 2;
        for (auto x : player_order) {
            int count_higher = 0;
            for (auto y : player_order)
                if (BotRoles[y].reputation > BotRoles[x].reputation) count_higher++;
            if (count_higher <= target_rank) median_rep = min(median_rep, BotRoles[x].reputation);
        }

        int best_target = -1, min_seen_rep = numeric_limits<int>::max();

        for (auto x : player_order) {
            if (BotRoles[x].reputation <= median_rep && !BotRoles[x].WasRoleblocked) {
                if (BotRoles[x].reputation < min_seen_rep) {
                    min_seen_rep = BotRoles[x].reputation;
                    best_target = x;
                }

                if (chance(gen) <= (max_reputation - BotRoles[x].reputation + 1)) {
                    if (BotRoles[x].bot_player_role == 3) {
                        BotRoles[num].Alive = false;
                        BotRoles[num].cause_of_death = -2;
                        BotRoles[x].killedSomeone = true;
                    }
                    else if (BotRoles[x].bot_player_role != 5) BotRoles[x].Roleblocked = true;
                    BotRoles[num].visited = x;
                    BotRoles[x].visitors.insert(num);
                    return;
                }
            }
        }

        if (best_target != -1) {
            if (BotRoles[best_target].bot_player_role == 3) {
                BotRoles[num].Alive = false;
                BotRoles[num].cause_of_death = -2;
                BotRoles[best_target].killedSomeone = true;
            }
            else if (BotRoles[best_target].bot_player_role != 5) BotRoles[best_target].Roleblocked = true;
            BotRoles[num].visited = best_target;
            BotRoles[best_target].visitors.insert(num);
            return;
        }
    }
}

void GotRoleblocked(int num) {
    if (num == 1) cout << "You got distracted and were unable to use your ability!\n";
    BotRoles[num].dialogue.push_back("I was distracted last night!");
}

int Medic(int num) {
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1) has_valid = true;
        if (!has_valid) {
            cout << "No valid players to protect tonight.\n";
            return -1;
        }

        cout << "Choose someone to protect (2 - " << player_amount << "):\n";
        int choose;
        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        BotRoles[choose].Guarded = true;
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
        cout << "You chose to protect Player " << choose << ".\n";
        return choose;
    }
    else {
        uniform_int_distribution<int> coin_flip(1, 2);
        uniform_int_distribution<int> chance(1, max(1, max_reputation));

        vector<int> player_order;
        player_order.reserve(player_amount + 1);
        int alive_count = 0, median_rep = numeric_limits<int>::min();
        for (int i = 1; i <= player_amount; ++i)
            if (i != num && BotRoles[i].cause_of_death != -1) {
                alive_count++;
                player_order.push_back(i);
            }
        if (player_order.empty()) return -1;
        shuffle(player_order.begin(), player_order.end(), gen);

        if (coin_flip(gen) == 1) {
            for (auto x : player_order) {
                if (BotRoles[x].reputation == max_reputation) {
                    BotRoles[x].Guarded = true;
                    BotRoles[num].visited = x;
                    BotRoles[x].visitors.insert(num);
                    return x;
                }
            }
        }
        int target_rank = (alive_count - 1) / 2;
        for (auto x : player_order) {
            int count_lower = 0;
            for (auto y : player_order)
                if (BotRoles[y].reputation < BotRoles[x].reputation) count_lower++;
            if (count_lower <= target_rank) median_rep = max(median_rep, BotRoles[x].reputation);
        }
        int best_target = -1, max_seen_rep = numeric_limits<int>::min();
        for (auto x : player_order) {
            if (BotRoles[x].reputation >= median_rep) {
                if (BotRoles[x].reputation > max_seen_rep) {
                    max_seen_rep = BotRoles[x].reputation;
                    best_target = x;
                }
                if (chance(gen) <= BotRoles[x].reputation) {
                    BotRoles[x].Guarded = true;
                    BotRoles[num].visited = x;
                    BotRoles[x].visitors.insert(num);
                    return x;
                }
            }
        }

        if (best_target != -1) {
            BotRoles[best_target].Guarded = true;
            BotRoles[num].visited = best_target;
            BotRoles[best_target].visitors.insert(num);
            return best_target;
        }
    }
    return -1;
}

void SerialKiller(int num) {
    int target = -1;

    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1) has_valid = true;
        if (!has_valid) return;

        cout << "Choose someone to attack tonight:\n";
        int choose;

        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }

            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        target = choose;
        cout << "You chose to attack Player " << target << ".\n";
    }
    else {
        vector<int> valid_targets;
        for (int i = 1; i <= player_amount; ++i)
            if (i != num && BotRoles[i].cause_of_death != -1)
                valid_targets.push_back(i);
        if (!valid_targets.empty()) {
            uniform_int_distribution<int> rand_target(0, valid_targets.size() - 1);
            target = valid_targets[rand_target(gen)];
        }
    }
    if (target != -1) {
        if (!BotRoles[target].Guarded) {
            BotRoles[target].Alive = false;
            BotRoles[target].cause_of_death = 3;
            BotRoles[num].killedSomeone = true;
        }
        else {
            if (num == 1) cout << "Your attack failed because the target was guarded!\n";
            BotRoles[target].dialogue.push_back("Someone saved me last night!");
        }
        BotRoles[num].visited = target;
        BotRoles[target].visitors.insert(num);
    }
}

void Werewolf(int num) {
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1 && Team[BotRoles[i].bot_player_role] != 2) has_valid = true;
        if (!has_valid) return;

        cout << "Choose someone to attack tonight:\n";
        int choose;
        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1 || Team[BotRoles[choose].bot_player_role] == 2) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }

            cin.ignore(numeric_limits<streamsize>::max(), '\n');

            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else if (choose > 1 && choose <= player_amount && Team[BotRoles[choose].bot_player_role] == 2)
                cout << "That's your teammate!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        vote[choose]++;
        cout << "Player 1 voted to attack Player " << choose << "\n";
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
    }
    else {
        vector<int> player_order;
        player_order.reserve(player_amount + 1);
        for (int i = 1; i <= player_amount; ++i)
            if (BotRoles[i].cause_of_death != -1 && Team[BotRoles[i].bot_player_role] != 2)
                player_order.push_back(i);
        if (player_order.empty()) return;
        shuffle(player_order.begin(), player_order.end(), gen);

        int bot_target = -1;
        uniform_int_distribution<int> coin_flip(1, max(1, werewolf_count + 2));
        uniform_int_distribution<int> chance(1, max(1, max_reputation));
        int flip = coin_flip(gen);

        if (flip == 1) {
            for (auto x : player_order) {
                if (BotRoles[x].reputation == max_reputation
                    && !(BotRoles[x].bot_player_role == 3 && BotRoles[x].WolfPreviouslyChecked)) {
                    bot_target = x;
                    break;
                }
            }
        }
        else if (flip % 2 == 0) {
            vector<int> valid_targets;
            for (auto x : player_order) {
                if (!(BotRoles[x].bot_player_role == 3 && BotRoles[x].WolfPreviouslyChecked))
                    valid_targets.push_back(x);
            }
            if (!valid_targets.empty()) {
                uniform_int_distribution<int> rand_target(0, valid_targets.size() - 1);
                bot_target = valid_targets[rand_target(gen)];
            }
        }

        if (bot_target == -1) {
            int alive_count = player_order.size(), median_rep = numeric_limits<int>::min();
            int target_rank = (alive_count - 1) / 2;
            for (auto x : player_order) {
                int count_lower = 0;
                for (auto y : player_order)
                    if (BotRoles[y].reputation < BotRoles[x].reputation) count_lower++;
                if (count_lower <= target_rank) median_rep = max(median_rep, BotRoles[x].reputation);
            }

            int best_target = -1, max_seen_rep = numeric_limits<int>::min();
            for (auto x : player_order) {
                if (BotRoles[x].reputation >= median_rep && !(BotRoles[x].bot_player_role == 3 && BotRoles[x].WolfPreviouslyChecked)) {
                    if (BotRoles[x].reputation > max_seen_rep) {
                        max_seen_rep = BotRoles[x].reputation;
                        best_target = x;
                    }
                    if (chance(gen) <= BotRoles[x].reputation) {
                        bot_target = x;
                        break;
                    }
                }
            }
            if (bot_target == -1) bot_target = best_target;
        }
        if (bot_target != -1) {
            vote[bot_target]++;
            BotRoles[num].visited = bot_target;
            BotRoles[bot_target].visitors.insert(num);
            if (Team[BotRoles[1].bot_player_role] == 2) cout << "Player "
                << num << " voted to attack Player " << bot_target << "\n";
        }
    }
}

void WolfSeer(int num) {
    int choose = -1;
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1 && Team[BotRoles[i].bot_player_role] != 2) has_valid = true;
        if (has_valid) {
            cout << "Choose someone to reveal their role:\n";

            while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1 || Team[BotRoles[choose].bot_player_role] == 2 || BotRoles[choose].WolfPreviouslyChecked) {
                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Please enter a valid number!\n";
                    continue;
                }

                cin.ignore(numeric_limits<streamsize>::max(), '\n');

                if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                    cout << "That player is dead!\n";
                else if (choose == 1)
                    cout << "That's you!\n";
                else if (choose > 1 && choose <= player_amount && Team[BotRoles[choose].bot_player_role] == 2)
                    cout << "That's your teammate!\n";
                else if (choose > 1 && choose <= player_amount && BotRoles[choose].WolfPreviouslyChecked) {
                    cout << "This player has already been checked (" << Roles[BotRoles[choose].bot_player_role] << ")\n";
                    cout << "Are you sure you would like to check again? [Yes]  [No]\n";
                    if (WaitForInput({"Yes","No"}) == "Yes") break;
                    cout << "Choose someone to reveal their role:\n";
                }
                else
                    cout << "That player doesn't exist!\n";
            }

            if (!BotRoles[choose].WolfPreviouslyChecked)
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

            cout << "You have revealed that Player " << choose << " is";
            char first_char = Roles[BotRoles[choose].bot_player_role][0];
            if (first_char == 'A' || first_char == 'E' || first_char == 'I' || first_char == 'O' || first_char == 'U')
                cout << " an ";
            else
                cout << " a ";
            cout << Roles[BotRoles[choose].bot_player_role] << ".\n";
        }
    }
    else {
        vector<int> valid_targets;
        for (int i = 1; i <= player_amount; ++i) {
            if (i != num && BotRoles[i].cause_of_death != -1 && Team[BotRoles[i].bot_player_role] != 2
                && !BotRoles[i].SelfReveal && !BotRoles[i].WolfPreviouslyChecked)
                valid_targets.push_back(i);
        }
        if (!valid_targets.empty()) {
            uniform_int_distribution<int> rand_target(0, valid_targets.size() - 1);
            choose = valid_targets[rand_target(gen)];
        }
    }

    if (choose != -1) {
        if (BotRoles[choose].bot_player_role == 1 && !BotRoles[choose].SelfReveal) vote[choose] += 3;
        else if (BotRoles[choose].bot_player_role == 7 && !BotRoles[choose].SelfReveal) vote[choose] += 3;
        else if (Team[BotRoles[choose].bot_player_role] == 3) vote[choose] -= 10;
        else vote[choose]++;
        BotRoles[choose].WolfPreviouslyChecked = true;

        if (num != 1 && Team[BotRoles[1].bot_player_role] == 2) {
            cout << "Player " << num << " (Wolf Seer) has revealed that Player " << choose << " is";
            char first_char = Roles[BotRoles[choose].bot_player_role][0];
            if (first_char == 'A' || first_char == 'E' || first_char == 'I' || first_char == 'O' || first_char == 'U')
                cout << " an ";
            else
                cout << " a ";
            cout << Roles[BotRoles[choose].bot_player_role] << ".\n";
        }
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
    }
    Werewolf(num);
}

void WolfShaman(int num) {
    int choose = -1;

    if (num == 1) {
        bool firstMessage = true;
        for (int i = 1; i <= player_amount; i++)
            if (BotRoles[i].Enchanted) {
                if (firstMessage) {
                    cout << "Enchanted players:\n";
                    firstMessage = false;
                }
                cout << "Player " << i << "\n";
            }
        if (!firstMessage) cout << "\n";

        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1 && !BotRoles[i].Enchanted) has_valid = true;
        if (has_valid) {
            cout << "Choose someone to enchant (2 - " << player_amount << "):\n";
            while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1
                   || Team[BotRoles[choose].bot_player_role] == 2 || BotRoles[choose].Enchanted) {
                if (cin.fail()) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Please enter a valid number!\n";
                    continue;
                }
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
                else if (choose == 1)
                    cout << "That's you!\n";
                else if (choose > 1 && choose <= player_amount && Team[BotRoles[choose].bot_player_role] == 2)
                    cout << "That's your teammate!\n";
                else if (choose > 1 && choose <= player_amount && BotRoles[choose].Enchanted)
                    cout << "That player has already been enchanted!\n";
                else
                    cout << "That player doesn't exist!\n";
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "You have enchanted Player " << choose << ".\n";
        }
        else cout << "Since you have enchanted every living player, you chose not to use your ability tonight.\n";
    }
    else {
        vector<int> valid_targets;
        for (int i = 1; i <= player_amount; ++i) {
            if (i != num && BotRoles[i].cause_of_death != -1 && Team[BotRoles[i].bot_player_role] != 2
                && !BotRoles[i].SelfReveal && !BotRoles[i].PreviouslyChecked && !BotRoles[i].Enchanted)
                valid_targets.push_back(i);
        }
        if (!valid_targets.empty()) {
            uniform_int_distribution<int> rand_target(0, valid_targets.size() - 1);
            choose = valid_targets[rand_target(gen)];
        }
    }
    if (choose != -1) {
        BotRoles[choose].Enchanted = true;
        if (num != 1 && Team[BotRoles[1].bot_player_role] == 2)
            cout << "Player " << num << " (Wolf Shaman) has enchanted Player " << choose << ".\n";
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
    }
    Werewolf(num);
}

void Seer(int num) {
    int choose = -1;
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1) has_valid = true;
        if (!has_valid) return;

        cout << "Choose someone to check (2 - " << player_amount << "):\n";
        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1 || BotRoles[choose].PreviouslyChecked) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose > 1 && choose <= player_amount && BotRoles[choose].PreviouslyChecked) {
                cout << "That player has already been checked, are you sure you want to check again?\n[Yes] [No]\n";
                if (WaitForInput({"Yes","No"}) == "Yes") break;
                cout << "Choose someone to check (2 - " << player_amount << "):\n";
            }
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        if (!BotRoles[choose].PreviouslyChecked)
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if ((Team[BotRoles[choose].bot_player_role] == 2 && !BotRoles[choose].Enchanted) ||
            (Team[BotRoles[choose].bot_player_role] != 2 && BotRoles[choose].Enchanted))
            cout << "Player " << choose << " is a Werewolf!\n";
        else cout << "Player " << choose << " is NOT a Werewolf!\n";
    }
    else {
        vector<int> valid_targets;
        for (int i = 1; i <= player_amount; i++) {
            if (i != num && BotRoles[i].cause_of_death != -1 && !BotRoles[i].PreviouslyChecked && !BotRoles[i].SelfReveal)
                valid_targets.push_back(i);
        }
        if (!valid_targets.empty()) {
            uniform_int_distribution<int> dist(0, valid_targets.size() - 1);
            choose = valid_targets[dist(gen)];
        }
    }

    if (choose != -1) {
        if (!BotRoles[num].SelfReveal) {
            BotRoles[num].dialogue.push_back("I'm a Seer.");
            BotRoles[num].reputationAffects[num] += 2;
            BotRoles[num].SelfReveal = true;
        }
        if (Team[BotRoles[choose].bot_player_role] == 2 || BotRoles[choose].Enchanted) {
            BotRoles[num].dialogue.push_back("Player " + to_string(choose) + " is a Werewolf!");
            BotRoles[num].reputationAffects[choose] -= (5 + max(BotRoles[num].reputation, 0));
            Accuse[num] = choose;
        }
        else {
            BotRoles[num].dialogue.push_back("Player " + to_string(choose) + " is NOT a Werewolf!");
            BotRoles[num].reputationAffects[choose] += (1 + max(BotRoles[num].reputation, 0));
        }
        BotRoles[choose].PreviouslyChecked = true;
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
    }
}

void Detective(int num) {
    int choose = -1;
    if (num == 1) {
        bool has_valid = false;
        for (int i = 2; i <= player_amount; i++)
            if (BotRoles[i].cause_of_death != -1) has_valid = true;
        if (!has_valid) return;

        cout << "Choose someone to investigate (2 - " << player_amount << "):\n";
        while (!(cin >> choose) || choose <= 1 || choose > player_amount || BotRoles[choose].cause_of_death == -1) {
            if (cin.fail()) {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                cout << "Please enter a valid number!\n";
                continue;
            }
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            if (choose > 1 && choose <= player_amount && BotRoles[choose].cause_of_death == -1)
                cout << "That player is dead!\n";
            else if (choose == 1)
                cout << "That's you!\n";
            else
                cout << "That player doesn't exist!\n";
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (!BotRoles[num].SelfReveal) {
            BotRoles[num].dialogue.push_back("I'm a Detective.");
            BotRoles[num].SelfReveal = true;
            BotRoles[num].reputationAffects[num] += 2;
        }
        if (BotRoles[choose].killedSomeone ||
            (BotRoles[choose].Enchanted && Team[BotRoles[choose].bot_player_role] != 2)) {
            cout << "Player " << choose << " has committed murder last night!\n";
            BotRoles[num].reputationAffects[choose] -= (5 + max(BotRoles[num].reputation, 0));
            BotRoles[num].dialogue.push_back("Player " + to_string(choose) + " killed someone last night!");
            BotRoles[num].reputationAffects[num] += 2;
            Accuse[num] = choose;
        }
        else {
            cout << "Player " << choose << " did not commit murder last night!\n";
            BotRoles[num].reputationAffects[choose] += (2 + max(BotRoles[num].reputation, 0));
            BotRoles[num].dialogue.push_back("Player " + to_string(choose) + " didn't kill anyone last night!");
            BotRoles[num].reputationAffects[num]++;
        }
        BotRoles[num].visited = choose;
        BotRoles[choose].visitors.insert(num);
    }
    else {
        uniform_int_distribution<int> chance(1, max(1, max_reputation));
        int alive_count = 0, median_rep = numeric_limits<int>::max();

        vector<int> player_order;
        player_order.reserve(player_amount + 1);
        for (int i = 1; i <= player_amount; ++i)
            if (i != num && BotRoles[i].cause_of_death != -1) {
                alive_count++;
                player_order.push_back(i);
            }
        if (player_order.empty()) return;
        shuffle(player_order.begin(), player_order.end(), gen);
        int target_rank = (alive_count - 1) / 2;
        for (auto x : player_order) {
            int count_higher = 0;
            for (auto y : player_order)
                if (BotRoles[y].reputation > BotRoles[x].reputation) count_higher++;
            if (count_higher <= target_rank) median_rep = min(median_rep, BotRoles[x].reputation);
        }

        int best_target = -1, min_seen_rep = numeric_limits<int>::max();

        for (auto x : player_order) {
            if (BotRoles[x].reputation <= median_rep && !BotRoles[x].SelfReveal) {
                if (BotRoles[x].reputation < min_seen_rep) {
                    min_seen_rep = BotRoles[x].reputation;
                    best_target = x;
                }

                if (chance(gen) <= (max_reputation - BotRoles[x].reputation + 1)) {
                    if (!BotRoles[num].SelfReveal) {
                        BotRoles[num].dialogue.push_back("I'm a Detective.");
                        BotRoles[num].SelfReveal = true;
                        BotRoles[num].reputationAffects[num] += 2;
                    }
                    if (BotRoles[x].killedSomeone ||
                        (BotRoles[x].Enchanted && Team[BotRoles[x].bot_player_role] != 2)) {
                        BotRoles[num].reputationAffects[x] -= (5 + max(BotRoles[num].reputation, 0));
                        BotRoles[num].dialogue.push_back("Player " + to_string(x) + " killed someone last night!");
                        BotRoles[num].reputationAffects[num]++;
                        Accuse[num] = x;
                        if (!BotRoles[x].Alive) {
                            if (Team[BotRoles[x].bot_player_role] != 1) BotRoles[num].dialogue.push_back("Fortunately, they have also passed away.");
                            else BotRoles[num].dialogue.push_back("Because player " + to_string(x) + " was a villager, they must have been enchanted!");
                        }
                    }
                    else {
                        BotRoles[num].reputationAffects[x] += (2 + max(BotRoles[num].reputation, 0));
                        BotRoles[num].dialogue.push_back("Player " + to_string(x) + " didn't kill anyone last night!");
                        BotRoles[num].reputationAffects[num]++;
                        if (!BotRoles[x].Alive) BotRoles[num].dialogue.push_back("Unfortunately, they have also passed away.");
                    }
                    BotRoles[num].visited = x;
                    BotRoles[x].visitors.insert(num);
                    return;
                }
            }
        }

        if (best_target != -1) {
            if (!BotRoles[num].SelfReveal) {
                BotRoles[num].dialogue.push_back("I'm a Detective.");
                BotRoles[num].SelfReveal = true;
                BotRoles[num].reputationAffects[num] += 2;
            }
            if (BotRoles[best_target].killedSomeone ||
            (BotRoles[best_target].Enchanted && Team[BotRoles[best_target].bot_player_role] != 2)) {
                BotRoles[num].reputationAffects[best_target] -= (5 + max(BotRoles[num].reputation, 0));
                BotRoles[num].dialogue.push_back("Player " + to_string(best_target) + " killed someone last night!");
                BotRoles[num].reputationAffects[num] += 2;
                Accuse[num] = best_target;
            }
            else {
                BotRoles[num].reputationAffects[best_target] += (2 + max(BotRoles[num].reputation, 0));
                BotRoles[num].dialogue.push_back("Player " + to_string(best_target) + " didn't kill anyone last night!");
                BotRoles[num].reputationAffects[num]++;
            }
            BotRoles[num].visited = best_target;
            BotRoles[best_target].visitors.insert(num);
            return;
        }
    }
}

void Response(int accuser, bool wasEvil)
{
    vector <int> alive_players;
    alive_players.reserve(20);
    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].Alive && i != accuser) alive_players.push_back(i);
    uniform_int_distribution<int> chanceTalk(1,2);
    shuffle(alive_players.begin(),alive_players.end(),gen);

    if (!wasEvil) {
        cout << "Player " << accuser << ": That player must have been enchanted then, I swear!\n";
        Pause(1000);
        if (BotRoles[accuser].reputation >= 5 && alive_players.size() > 4) {
            cout << "Player " << alive_players.back() << ": Could it be the hung player was enchanted?\n";
            Pause(1000);
        }
    }

    vector <string> Praise = {
        "Wow, great job Player " + to_string(accuser) + "!",
        "Turns out, Player " + to_string(accuser) + " was right after all.",
        "Nicely done everyone.",
        "An evil gone. Huzzah!",
        "Keep it up like this tomorrow guys!",
        "An amazing hang to end the day with.",
    };
    vector <string> Criticize = {
        "Player " + to_string(accuser) + " lied!",
        "We have to hang Player " + to_string(accuser) + " tomorrow!",
        "We mislynched!",
        "Why did we hang a member of the village!",
        "Kill the traitor who misled us!",
        "This is not good at all guys...",
    };

    shuffle(Praise.begin(),Praise.end(),gen);
    shuffle(Criticize.begin(),Criticize.end(),gen);

    int ResponseAmount = chanceTalk(gen);
    if (!alive_players.empty())
        ResponseAmount = min(ResponseAmount, (int)alive_players.size());
    else return;

    for (int i = 0; i < ResponseAmount; i++) {
        cout << "Player " << alive_players[i] << ": ";
        if (wasEvil) cout << Praise[i];
        else cout << Criticize[i];
        cout << "\n";
        Pause(1000);
    }
}

bool CheckGameOver(int day, int village_count, int werewolf_count, int solo_count);

void DayGameplay() {
    cout << "\n----- DAY " << day << " -----\n";
    vote.assign(20,0);

    cout << "\n---- Deaths ----\n";
    bool someoneDied = false;
    for (int i = 1; i <= player_amount; i++) {
        if (!BotRoles[i].Alive && BotRoles[i].cause_of_death != -1) {
            if (BotRoles[i].cause_of_death == -2) cout << "Player " << i << " died because they tried to distract a Serial Killer.\n";
            else if (BotRoles[i].cause_of_death == -3) cout << "Player " << i << " was slain by an Avenger.\n";
            else if (BotRoles[i].cause_of_death == 2) cout << "Player " << i << " was mauled by the werewolves.\n";
            else cout << "Player " << i << " was killed by a " << Roles[BotRoles[i].cause_of_death] << ".\n";
            cout << "They were ";
            char first_char = Roles[BotRoles[i].bot_player_role][0];
            if (first_char == 'A' || first_char == 'E' || first_char == 'I' || first_char == 'O' || first_char == 'U') cout << "an ";
            else cout << "a ";
            cout << Roles[BotRoles[i].bot_player_role] << ".\n";
            if (Team[BotRoles[i].bot_player_role] == 2) werewolf_count--;
            else if (Team[BotRoles[i].bot_player_role] == 3) solo_count--;
            else village_count--;
            BotRoles[i].cause_of_death = -1;
            BotRoles[i].Enchanted = false;
            someoneDied = true;
        }
    }
    if (!someoneDied) cout << "Nobody died last night!\n";
    cout << "----------------\n\n";
    Pause(1000);

    if (CheckGameOver(day, village_count, werewolf_count, solo_count)) return;

    for (int i = 1; i <= player_amount; i++) {
        if (!BotRoles[i].Alive) {
            BotRoles[i].dialogue.clear();
            BotRoles[i].reputationAffects.assign(20, 0);
            continue;
        }
        BotRoles[i].Guarded = false;
        if (BotRoles[i].Roleblocked) BotRoles[i].WasRoleblocked = true;
        else BotRoles[i].WasRoleblocked = false;
        BotRoles[i].Roleblocked = false;
        BotRoles[i].killedSomeone = false;
        for (const auto& line : BotRoles[i].dialogue) {
            if (i == 1) cout << "You: ";
            else cout << "Player " << i << ": ";
            cout << line << "\n";
            Pause(1000);
        }
        BotRoles[i].dialogue.clear();
        for (int j = 1; j <= player_amount; j++) {
            BotRoles[j].reputation += BotRoles[i].reputationAffects[j];
        }
        BotRoles[i].reputationAffects.assign(20, 0);
    }

    max_reputation = 0;
    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].Alive) max_reputation = max(max_reputation, BotRoles[i].reputation);
    }

    int min_rep = INT_MAX, sus_player = -1;
    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].Alive && BotRoles[i].reputation < min_rep && BotRoles[i].reputation <= -5) {
            min_rep = BotRoles[i].reputation;
            sus_player = i;
        }
    }

    Pause(800);
    if (sus_player != -1) {
        int avenged = -1;
        if (sus_player == 1) {
            cout << "\nYou have been voted to be executed!\n";
            if (BotRoles[1].bot_player_role == 9) Avenger(1,avenged);
        }
        else {
            cout << "\nPlayer " << sus_player << " has been voted to be executed.\n";
            cout << "They were ";
            char first_char = Roles[BotRoles[sus_player].bot_player_role][0];
            if (first_char == 'A' || first_char == 'E' || first_char == 'I' || first_char == 'O' || first_char == 'U') cout << "an ";
            else cout << "a ";
            cout << Roles[BotRoles[sus_player].bot_player_role] << "!\n\n";

            if (BotRoles[sus_player].bot_player_role == 9) {
                for (int i = 1; i <= player_amount; i++)
                    if (Accuse[i] == sus_player && BotRoles[i].reputation < 5 && BotRoles[i].Alive) {
                        avenged = i;
                        break;
                    }
                if (avenged != -1) {
                    BotRoles[avenged].Alive = false;
                    BotRoles[avenged].cause_of_death = -3;
                    BotRoles[sus_player].killedSomeone = true;
                } else {
                    Avenger(sus_player, avenged);
                }

                if (avenged != -1) {
                    cout << "Their vengeful soul has attacked player " << avenged << "!\n";
                }
            }
        }
        BotRoles[sus_player].Alive = false;
        BotRoles[sus_player].cause_of_death = -1;
        if (avenged != -1) {
            cout << "Player " << avenged << " was ";
            char first_char = Roles[BotRoles[avenged].bot_player_role][0];
            if (first_char == 'A' || first_char == 'E' || first_char == 'I' || first_char == 'O' || first_char == 'U') cout << "an ";
            else cout << "a ";
            cout << Roles[BotRoles[avenged].bot_player_role] << ".\n";
            if (Team[BotRoles[avenged].bot_player_role] == 2) werewolf_count--;
            else if (Team[BotRoles[avenged].bot_player_role] == 3) solo_count--;
            else village_count--;
            BotRoles[avenged].cause_of_death = -1;
            BotRoles[avenged].Enchanted = false;
        }
        Pause(1000);
        if (Team[BotRoles[sus_player].bot_player_role] == 2) {
            werewolf_count--;
            for (int i = 1; i <= player_amount; i++)
                if (BotRoles[i].Alive && Accuse[i] == sus_player) {
                    BotRoles[i].reputation += 4;
                    Response(i,1);
                    Accuse[i] = 0;
                }
        }
        else if (Team[BotRoles[sus_player].bot_player_role] == 3) {
            solo_count--;
            for (int i = 1; i <= player_amount; i++)
                if (BotRoles[i].Alive && Accuse[i] == sus_player) {
                    BotRoles[i].reputation += 3;
                    Response(i,1);
                    Accuse[i] = 0;
                }
        }
        else {
            village_count--;
            for (int i = 1; i <= player_amount; i++)
                if (BotRoles[i].Alive && Accuse[i] == sus_player) {
                    BotRoles[i].reputation += (-9 + (BotRoles[i].reputation / 2));
                    Response(i,0);
                    Accuse[i] = 0;
                }
        }
        bool hasEnchanted = false;
        if (BotRoles[sus_player].Enchanted) {
            for (int j = 1; j <= player_amount; j++) {
                if (BotRoles[j].Enchanted) {
                    BotRoles[j].Enchanted = false;
                    hasEnchanted = true;
                }
            }
        }
        if (hasEnchanted && Team[BotRoles[1].bot_player_role] == 2) {
            cout << "\nAll enchanted players have been freed!\n";
            Pause(1000);
        }

        max_reputation = 0;
        for (int i = 1; i <= player_amount; i++)
            if (BotRoles[i].Alive) max_reputation = max(max_reputation, BotRoles[i].reputation);
    }
    else {
        cout << "Nobody was executed.\n";
        Pause(1000);
    }
    if (CheckGameOver(day, village_count, werewolf_count, solo_count)) return;
}

void NightGameplay() {
    int player_protect[20] = {0};
    cout << "\n----- NIGHT " << day << " -----\n";

    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 5) Escort(i);

    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 4) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else player_protect[i] = Medic(i);
        }
    }

    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 1) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else Seer(i);
        }
    }

    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 3) {
            SerialKiller(i);
            if (i == 1) {
                for (int v : BotRoles[i].visitors) {
                    if (BotRoles[v].bot_player_role == 5) {
                        cout << "You killed an Escort who visited you!\n";
                        break;
                    }
                }
            }
            BotRoles[i].Roleblocked = false;
        }
    }

    if (Team[BotRoles[1].bot_player_role] == 2) {
        cout << "Your teammates are: ";
        bool has_teammate = false;
        for (int i = 2; i <= player_amount; i++) {
            if (Team[BotRoles[i].bot_player_role] == 2) {
                cout << "\n" << "Player " << i << " (" << Roles[BotRoles[i].bot_player_role] << ")";
                has_teammate = true;
                if (BotRoles[i].cause_of_death == -1) cout << " (Dead)";
            }
        }
        if (!has_teammate) cout << "None (You are alone)";
        cout << "\n\n";
    }

    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 6) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else WolfSeer(i);
        }

    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 8) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else WolfShaman(i);
        }

    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 2) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else Werewolf(i);
        }
    }

    int max_vote = 0, attack_player = -1;
    for (int i = 1; i <= player_amount; i++) {
        if (vote[i] > max_vote) {
            max_vote = vote[i];
            attack_player = i;
        }
    }

    if (attack_player != -1) {
        if (Team[BotRoles[1].bot_player_role] == 2)
            cout << "The werewolves chose to attack Player " << attack_player << ".\n";

        if (!BotRoles[attack_player].Guarded && BotRoles[attack_player].bot_player_role != 3) {
            BotRoles[attack_player].Alive = false;
            BotRoles[attack_player].cause_of_death = 2;
            for (int i = 1; i <= player_amount; i++)
                if (Team[BotRoles[i].bot_player_role] == 2 && BotRoles[i].cause_of_death != -1) BotRoles[i].killedSomeone = true;
        }
        else {
            if (Team[BotRoles[1].bot_player_role] == 2) cout << "Your team's attack failed because the target was guarded or immune!\n";
            for (int i = 1; i <= player_amount; i++)
                if (player_protect[i] == attack_player) {
                    if (i == 1) cout << "The player you protected was saved by you!\n";
                    else if (attack_player == 1) cout << "Someone saved you from an attack!\n";
                    if (!BotRoles[i].SelfReveal) BotRoles[i].dialogue.push_back("I am a Medic!");
                    BotRoles[i].dialogue.push_back("I saved Player " + to_string(attack_player) + " last night!");
                    BotRoles[attack_player].dialogue.push_back("Someone saved me last night!");
                    BotRoles[attack_player].reputationAffects[i] += 3;
                    BotRoles[i].reputationAffects[attack_player]++;
                    BotRoles[i].SelfReveal = true;
                }
        }
    }
    else if (Team[BotRoles[1].bot_player_role] == 2)
        cout << "The wolves chose not to attack anyone tonight.\n";

    int temp_val = 0;
    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 9 && !BotRoles[i].Alive)
            Avenger(i,temp_val);

    for (int i = 1; i <= player_amount; i++) {
        if (BotRoles[i].cause_of_death != -1 && BotRoles[i].bot_player_role == 7) {
            if (BotRoles[i].Roleblocked) GotRoleblocked(i);
            else Detective(i);
        }
    }

    if (!BotRoles[1].Alive && BotRoles[1].cause_of_death != -1) {
        cout << "\nYou died!\n";
        if (BotRoles[1].cause_of_death == -2) cout << "You tried to distract a Serial Killer and got killed for it!\n";
        else if (BotRoles[1].cause_of_death == -3) cout << "An Avenger has taken you down with them!\n";
        else cout << "You were killed by a " << Roles[BotRoles[1].cause_of_death] << ".\n";
    }
    else if (BotRoles[1].cause_of_death == -1)
        cout << "\nYou are now dead and buried. Enjoy the chaos!\n";
    else if (BotRoles[1].bot_player_role == 0)
        cout << "\nYou slept peacefully through the night because you had nothing to do.\n";
}

bool CheckGameOver(int day, int village_count, int werewolf_count, int solo_count) {
    int total_players = village_count + werewolf_count + solo_count;
    if (total_players == 0 || day >= 10) return true;
    if (solo_count > 0 && (village_count + werewolf_count <= solo_count)) return true;
    if (solo_count == 0 && werewolf_count > 0 && werewolf_count >= village_count) return true;
    if (werewolf_count == 0 && solo_count == 0 && village_count > 0) return true;
    return false;
}

int main() {
    cout << "----- Werewolf -----\n[Start]   [Exit]\n";
    string choice = WaitForInput({"Start", "Exit"});
    if (choice == "Exit") return 0;

    ChoosePlayerAmount();
    ChooseRole();

    werewolves.reserve(10);
    for (int i = 1; i <= player_amount; i++)
        if (BotRoles[i].bot_player_role == 2)
            werewolves.push_back(i);

//    cout << "----- FOR DEBUGGING PURPOSES (DO NOT REMOVE) -----\n";
//    for (int i = 1; i <= player_amount; i++) {
//        cout << "Player " << i << ": ";
//        cout << Roles[BotRoles[i].bot_player_role];
//        cout << "\n";
//    }

    while (!CheckGameOver(day, village_count, werewolf_count, solo_count)) {
        NightGameplay();
        day++;
        DayGameplay();
    }

    cout << "\n=== GAME OVER ===\n";
    if (solo_count > 0 && village_count + werewolf_count <= solo_count) cout << "The Serial Killer wins!\n\n";
    else if (solo_count == 0 && werewolf_count > 0 && werewolf_count >= village_count) cout << "The Werewolves win!\n\n";
    else if (werewolf_count == 0 && solo_count == 0 && village_count > 0) cout << "The Village wins!\n\n";
    else cout << "It's a draw!\n\n";

    cout << "==== OVERVIEW ====\n";
    for (int i = 1; i <= player_amount; i++) {
        cout << "Player " << i << ": ";
        cout << Roles[BotRoles[i].bot_player_role];
        if (BotRoles[i].Alive) cout << " (Alive)";
        else cout << " (Dead)";
        cout << "\n";
    }
    return 0;
}
