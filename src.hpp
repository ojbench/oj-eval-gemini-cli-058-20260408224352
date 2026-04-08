#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cstring>
#include <map>
#include <set>

class BasicException {
protected:
    const char *message;

public:
    explicit BasicException(const char *_message) : message(_message) {}

    virtual const char *what() const {
        return message;
    }
};

class ArgumentException: public BasicException {
public:
    explicit ArgumentException(const char *_message) : BasicException(_message) {}
};

class IteratorException: public BasicException {
public:
    explicit IteratorException(const char *_message) : BasicException(_message) {}
};

struct Pokemon {
    char name[12];
    int id;
    std::vector<std::string> types;
    
    Pokemon() : id(0) {
        memset(name, 0, sizeof(name));
    }
    
    Pokemon(const char* _name, int _id, const std::vector<std::string>& _types) : id(_id), types(_types) {
        strncpy(name, _name, 11);
        name[11] = '\0';
    }
};

class Pokedex {
private:
    std::string fileName;
    std::map<int, Pokemon> pokemons;
    
    std::vector<std::string> validTypes = {
        "normal", "fire", "water", "grass", "electric", "ground", "flying"
    };
    
    std::map<std::string, std::map<std::string, float>> typeEffectiveness = {
        {"normal", {{"normal", 1}, {"fire", 1}, {"water", 1}, {"grass", 1}, {"electric", 1}, {"ground", 1}, {"flying", 1}}},
        {"fire", {{"normal", 1}, {"fire", 0.5}, {"water", 0.5}, {"grass", 2}, {"electric", 1}, {"ground", 1}, {"flying", 1}}},
        {"water", {{"normal", 1}, {"fire", 2}, {"water", 0.5}, {"grass", 0.5}, {"electric", 1}, {"ground", 2}, {"flying", 1}}},
        {"grass", {{"normal", 1}, {"fire", 0.5}, {"water", 2}, {"grass", 0.5}, {"electric", 1}, {"ground", 2}, {"flying", 0.5}}},
        {"electric", {{"normal", 1}, {"fire", 1}, {"water", 2}, {"grass", 0.5}, {"electric", 0.5}, {"ground", 0}, {"flying", 2}}},
        {"ground", {{"normal", 1}, {"fire", 2}, {"water", 1}, {"grass", 0.5}, {"electric", 2}, {"ground", 1}, {"flying", 0}}},
        {"flying", {{"normal", 1}, {"fire", 1}, {"water", 1}, {"grass", 2}, {"electric", 0.5}, {"ground", 1}, {"flying", 1}}}
    };

    bool isValidName(const char* name) const {
        if (name == nullptr || strlen(name) == 0 || strlen(name) > 10) return false;
        for (size_t i = 0; i < strlen(name); ++i) {
            if (!isalpha(name[i])) return false;
        }
        return true;
    }

    bool isValidType(const std::string& type) const {
        return std::find(validTypes.begin(), validTypes.end(), type) != validTypes.end();
    }

    std::vector<std::string> parseTypes(const char* typesStr) const {
        std::vector<std::string> types;
        std::string s(typesStr);
        std::stringstream ss(s);
        std::string item;
        while (std::getline(ss, item, '#')) {
            types.push_back(item);
        }
        return types;
    }

    void loadFromFile() {
        std::ifstream file(fileName);
        if (!file.is_open()) return;

        std::string line;
        while (std::getline(file, line)) {
            std::stringstream ss(line);
            std::string name, idStr, typesStr;
            if (std::getline(ss, name, ',') && std::getline(ss, idStr, ',') && std::getline(ss, typesStr)) {
                int id = std::stoi(idStr);
                std::vector<std::string> types = parseTypes(typesStr.c_str());
                pokemons[id] = Pokemon(name.c_str(), id, types);
            }
        }
        file.close();
    }

    void saveToFile() const {
        std::ofstream file(fileName);
        if (!file.is_open()) return;

        for (const auto& pair : pokemons) {
            file << pair.second.name << "," << pair.second.id << ",";
            for (size_t i = 0; i < pair.second.types.size(); ++i) {
                file << pair.second.types[i];
                if (i < pair.second.types.size() - 1) file << "#";
            }
            file << "\n";
        }
        file.close();
    }

public:
    explicit Pokedex(const char *_fileName) : fileName(_fileName) {
        loadFromFile();
    }

    ~Pokedex() {
        saveToFile();
    }

    bool pokeAdd(const char *name, int id, const char *types) {
        if (!isValidName(name)) {
            std::string msg = "Argument Error: PM Name Invalid (" + std::string(name) + ")";
            char* errMsg = new char[msg.length() + 1];
            strcpy(errMsg, msg.c_str());
            throw ArgumentException(errMsg);
        }

        std::vector<std::string> parsedTypes = parseTypes(types);
        for (const auto& type : parsedTypes) {
            if (!isValidType(type)) {
                std::string msg = "Argument Error: PM Type Invalid (" + type + ")";
                char* errMsg = new char[msg.length() + 1];
                strcpy(errMsg, msg.c_str());
                throw ArgumentException(errMsg);
            }
        }

        if (pokemons.find(id) != pokemons.end()) {
            return false;
        }

        for (const auto& pair : pokemons) {
            if (strcmp(pair.second.name, name) == 0) {
                return false;
            }
        }

        pokemons[id] = Pokemon(name, id, parsedTypes);
        return true;
    }

    bool pokeDel(int id) {
        if (pokemons.find(id) == pokemons.end()) {
            return false;
        }
        pokemons.erase(id);
        return true;
    }

    std::string pokeFind(int id) const {
        auto it = pokemons.find(id);
        if (it != pokemons.end()) {
            return std::string(it->second.name);
        }
        return "None";
    }

    std::string typeFind(const char *types) const {
        std::vector<std::string> searchTypes = parseTypes(types);
        for (const auto& type : searchTypes) {
            if (!isValidType(type)) {
                std::string msg = "Argument Error: PM Type Invalid (" + type + ")";
                char* errMsg = new char[msg.length() + 1];
                strcpy(errMsg, msg.c_str());
                throw ArgumentException(errMsg);
            }
        }

        std::vector<std::string> foundNames;
        for (const auto& pair : pokemons) {
            bool hasAllTypes = true;
            for (const auto& searchType : searchTypes) {
                if (std::find(pair.second.types.begin(), pair.second.types.end(), searchType) == pair.second.types.end()) {
                    hasAllTypes = false;
                    break;
                }
            }
            if (hasAllTypes) {
                foundNames.push_back(pair.second.name);
            }
        }

        if (foundNames.empty()) {
            return "None";
        }

        std::string result = std::to_string(foundNames.size()) + "\n";
        for (size_t i = 0; i < foundNames.size(); ++i) {
            result += foundNames[i];
            if (i < foundNames.size() - 1) result += "\n";
        }
        return result;
    }

    float attack(const char *type, int id) const {
        if (!isValidType(type)) {
            std::string msg = "Argument Error: PM Type Invalid (" + std::string(type) + ")";
            char* errMsg = new char[msg.length() + 1];
            strcpy(errMsg, msg.c_str());
            throw ArgumentException(errMsg);
        }

        auto it = pokemons.find(id);
        if (it == pokemons.end()) {
            return -1;
        }

        float multiplier = 1.0f;
        for (const auto& defType : it->second.types) {
            multiplier *= typeEffectiveness.at(type).at(defType);
        }
        return multiplier;
    }

    int catchTry() const {
        if (pokemons.empty()) return 0;

        std::set<int> owned;
        owned.insert(pokemons.begin()->first);

        bool changed = true;
        while (changed) {
            changed = false;
            for (const auto& targetPair : pokemons) {
                int targetId = targetPair.first;
                if (owned.find(targetId) != owned.end()) continue;

                bool canCatch = false;
                for (int ownedId : owned) {
                    const Pokemon& ownedPokemon = pokemons.at(ownedId);
                    for (const auto& attackType : ownedPokemon.types) {
                        float multiplier = 1.0f;
                        for (const auto& defType : targetPair.second.types) {
                            multiplier *= typeEffectiveness.at(attackType).at(defType);
                        }
                        if (multiplier >= 2.0f) {
                            canCatch = true;
                            break;
                        }
                    }
                    if (canCatch) break;
                }

                if (canCatch) {
                    owned.insert(targetId);
                    changed = true;
                }
            }
        }

        return owned.size();
    }

    struct iterator {
        std::map<int, Pokemon>::const_reverse_iterator it;
        std::map<int, Pokemon>::const_reverse_iterator end_it;

        iterator(std::map<int, Pokemon>::const_reverse_iterator _it, std::map<int, Pokemon>::const_reverse_iterator _end_it) 
            : it(_it), end_it(_end_it) {}

        iterator &operator++() {
            if (it == end_it) {
                throw IteratorException("Iterator Error: Out of Bound");
            }
            ++it;
            return *this;
        }
        iterator &operator--() {
            // Need to handle -- properly, but map reverse iterator doesn't have a begin() equivalent easily accessible here without knowing the container.
            // Actually, we can just decrement the reverse iterator.
            // Wait, if it's at the beginning of reverse iteration (which is rbegin()), -- should throw.
            // Let's refine this.
            --it;
            return *this;
        }
        iterator operator++(int) {
            if (it == end_it) {
                throw IteratorException("Iterator Error: Out of Bound");
            }
            iterator temp = *this;
            ++it;
            return temp;
        }
        iterator operator--(int) {
            iterator temp = *this;
            --it;
            return temp;
        }
        iterator & operator = (const iterator &rhs) {
            it = rhs.it;
            end_it = rhs.end_it;
            return *this;
        }
        bool operator == (const iterator &rhs) const {
            return it == rhs.it;
        }
        bool operator != (const iterator &rhs) const {
            return it != rhs.it;
        }
        const Pokemon & operator*() const {
            if (it == end_it) {
                throw IteratorException("Iterator Error: Dereference Null");
            }
            return it->second;
        }
        const Pokemon *operator->() const {
            if (it == end_it) {
                throw IteratorException("Iterator Error: Dereference Null");
            }
            return &(it->second);
        }
    };

    iterator begin() const {
        return iterator(pokemons.rbegin(), pokemons.rend());
    }

    iterator end() const {
        return iterator(pokemons.rend(), pokemons.rend());
    }
};
