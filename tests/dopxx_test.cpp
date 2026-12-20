#include "dopxx.hpp"

#include <array>
#include <deque>
#include <gtest/gtest.h>
#include <list>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

namespace {

struct Position {
    int x = 0;
    int y = 0;
};

struct Velocity {
    int dx = 0;
    int dy = 0;
};

struct Player {
    std::string name;
    int health = 100;

    Player() = default;

    Player(std::string name_, int health_) : health(health_) {
        name = std::move(name_);
    }
};

struct Config {
    std::vector<int> values;
    bool enabled = true;

    Config() = default;

    Config(std::vector<int> values_, bool enabled_)
        : values(std::move(values_)), enabled(enabled_) {}
};

}  // namespace

TEST(DataBlockTest, constructs_components) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);

    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              1);
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dy; }),
              4);
}

TEST(ReadViewTest, reads_each_component) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);

    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.y; }),
              2);
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dx; }),
              3);
}

TEST(ReadViewTest, supports_void_result) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);

    bool called = false;
    view.read_with<Position>([&called](const Position& position) {
        called = position.x == 1 && position.y == 2;
    });

    EXPECT_TRUE(called);
}

TEST(WriteBuffTest, keeps_changes_in_buffer_until_sync_all) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);
    dop::WriteBuff<Position, Velocity> writer(block);

    EXPECT_FALSE(writer.sync_all());

    auto result = writer.write_with<Position>([](Position& position) {
        position.x = 10;
        return position.x;
    });

    EXPECT_EQ(result, 10);
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              1);
    EXPECT_FALSE(writer.sync<Velocity>());

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              10);
    EXPECT_FALSE(writer.sync_all());
}

TEST(WriteBuffTest, sync_all_commits_every_component) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);
    dop::WriteBuff<Position, Velocity> writer(block);

    writer.write_with<Position>([](Position& position) {
        position.x = 11;
        position.y = 12;
    });
    writer.write_with<Velocity>([](Velocity& velocity) {
        velocity.dx = 13;
        velocity.dy = 14;
    });

    EXPECT_TRUE(writer.sync_all());

    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) {
                      return position.x + position.y;
                  }),
              23);
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) {
                      return velocity.dx + velocity.dy;
                  }),
              27);
}

TEST(WriteBuffTest, supports_void_write_result) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);
    dop::WriteBuff<Position, Velocity> writer(block);

    writer.write_with<Velocity>([](Velocity& velocity) {
        velocity.dx = 7;
    });

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dx; }),
              7);
}

TEST(WriteBuffTest, reuses_buffer_after_sync_all) {
    dop::DataBlock<Position> block(Position{1, 2});
    dop::ReadView<Position> view(block);
    dop::WriteBuff<Position> writer(block);

    writer.write_with<Position>([](Position& position) { position.x = 10; });
    EXPECT_TRUE(writer.sync_all());

    writer.write_with<Position>([](Position& position) { position.y = 20; });
    EXPECT_TRUE(writer.sync_all());

    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              10);
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.y; }),
              20);
}

TEST(WriteBuffTest, sync_single_component) {
    dop::DataBlock<Position> block(Position{1, 2});
    dop::ReadView<Position> view(block);
    dop::WriteBuff<Position> writer(block);

    EXPECT_FALSE(writer.sync<Position>());

    writer.write_with<Position>([](Position& position) { position.x = 9; });

    EXPECT_TRUE(writer.sync<Position>());
    EXPECT_FALSE(writer.sync<Position>());
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              9);
}

TEST(WriteBuffTest, tracks_dirty_components_independently) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);
    dop::WriteBuff<Position, Velocity> writer(block);

    writer.write_with<Position>([](Position& position) { position.x = 10; });
    writer.write_with<Velocity>([](Velocity& velocity) { velocity.dx = 20; });

    EXPECT_TRUE(writer.sync<Position>());
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              10);
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dx; }),
              3);

    EXPECT_TRUE(writer.sync<Velocity>());
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dx; }),
              20);
}

TEST(WriteBuffTest, refreshes_component_after_partial_sync) {
    dop::DataBlock<Position, Velocity> block(Position{1, 2}, Velocity{3, 4});
    dop::ReadView<Position, Velocity> view(block);
    dop::WriteBuff<Position, Velocity> writer(block);

    writer.write_with<Position>([](Position& position) { position.x = 10; });
    writer.write_with<Velocity>([](Velocity& velocity) { velocity.dx = 20; });

    EXPECT_TRUE(writer.sync<Position>());

    writer.write_with<Position>([](Position& position) { position.y = 30; });
    EXPECT_TRUE(writer.sync_all());

    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              10);
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.y; }),
              30);
    EXPECT_EQ(view.read_with<Velocity>(
                  [](const Velocity& velocity) { return velocity.dx; }),
              20);
}

TEST(StandardContainerTest, vector_and_string) {
    using Values = std::vector<int>;
    using Text = std::string;

    dop::DataBlock<Values, Text> block(Values{1, 2, 3}, Text{"initial"});
    dop::ReadView<Values, Text> view(block);
    dop::WriteBuff<Values, Text> writer(block);

    EXPECT_EQ(view.read_with<Values>(
                  [](const Values& values) { return values.size(); }),
              3u);
    EXPECT_EQ(view.read_with<Text>([](const Text& text) { return text; }),
              "initial");

    writer.write_with<Values>([](Values& values) { values.push_back(4); });
    writer.write_with<Text>([](Text& text) { text += "!"; });

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Values>(
                  [](const Values& values) { return values.back(); }),
              4);
    EXPECT_EQ(view.read_with<Text>([](const Text& text) { return text; }),
              "initial!");
}

TEST(StandardContainerTest, associative_containers) {
    using Map = std::map<std::string, int>;
    using UnorderedMap = std::unordered_map<int, std::string>;
    using Set = std::set<int>;

    dop::DataBlock<Map, UnorderedMap, Set> block(
        Map{{"a", 1}}, UnorderedMap{{1, "one"}}, Set{1, 2});
    dop::ReadView<Map, UnorderedMap, Set> view(block);
    dop::WriteBuff<Map, UnorderedMap, Set> writer(block);

    writer.write_with<Map>([](Map& map) { map["b"] = 2; });
    writer.write_with<UnorderedMap>(
        [](UnorderedMap& map) { map[2] = "two"; });
    writer.write_with<Set>([](Set& set) { set.insert(3); });

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Map>(
                  [](const Map& map) { return map.at("b"); }),
              2);
    EXPECT_EQ(view.read_with<UnorderedMap>(
                  [](const UnorderedMap& map) { return map.at(2); }),
              "two");
    EXPECT_EQ(view.read_with<Set>(
                  [](const Set& set) { return set.size(); }),
              3u);
}

TEST(StandardContainerTest, sequence_and_array_containers) {
    using Deque = std::deque<int>;
    using List = std::list<std::string>;
    using Array = std::array<int, 3>;

    dop::DataBlock<Deque, List, Array> block(
        Deque{1, 2}, List{"a", "b"}, Array{1, 2, 3});
    dop::ReadView<Deque, List, Array> view(block);
    dop::WriteBuff<Deque, List, Array> writer(block);

    writer.write_with<Deque>([](Deque& deque) { deque.push_front(0); });
    writer.write_with<List>([](List& list) { list.push_back("c"); });
    writer.write_with<Array>([](Array& array) { array[1] = 20; });

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Deque>(
                  [](const Deque& deque) { return deque.front(); }),
              0);
    EXPECT_EQ(view.read_with<List>(
                  [](const List& list) { return list.size(); }),
              3u);
    EXPECT_EQ(view.read_with<Array>(
                  [](const Array& array) { return array[1]; }),
              20);
}

TEST(CustomDataTest, custom_classes) {
    dop::DataBlock<Position, Player, Config> block(
        Position{1, 2}, Player{"hero", 100},
        Config{std::vector<int>{1, 2, 3}, true});
    dop::ReadView<Position, Player, Config> view(block);
    dop::WriteBuff<Position, Player, Config> writer(block);

    writer.write_with<Position>([](Position& position) { position.x += 10; });
    writer.write_with<Player>([](Player& player) { player.health -= 20; });
    writer.write_with<Config>([](Config& config) {
        config.values.push_back(4);
        config.enabled = false;
    });

    EXPECT_TRUE(writer.sync_all());
    EXPECT_EQ(view.read_with<Position>(
                  [](const Position& position) { return position.x; }),
              11);
    EXPECT_EQ(view.read_with<Player>(
                  [](const Player& player) { return player.health; }),
              80);
    EXPECT_EQ(view.read_with<Player>(
                  [](const Player& player) { return player.name; }),
              "hero");
    EXPECT_EQ(view.read_with<Config>(
                  [](const Config& config) { return config.values.size(); }),
              4u);
    EXPECT_FALSE(view.read_with<Config>(
        [](const Config& config) { return config.enabled; }));
}
