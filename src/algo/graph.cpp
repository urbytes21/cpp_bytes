#include <forward_list>
#include <iomanip>
#include <iostream>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>
#include "harness/Byte.h"
#include "harness/Logger.h"

namespace {
struct Vertex {
  int id;
  Vertex(int id) : id(id){};
};

class IGraph {
 public:
  virtual ~IGraph() = default;
  virtual void add_vertex(const Vertex& v) = 0;
  virtual void remove_vertex(const Vertex& v) = 0;

  virtual void add_edge(const std::pair<Vertex, Vertex>& edge) = 0;
  virtual void remove_edge(const std::pair<Vertex, Vertex>& edge) = 0;
};

/// @brief Adjacency Matrix Graph
class AMG : public IGraph {
 public:
  explicit AMG(std::vector<std::pair<Vertex, Vertex>> ed) {
    for (const auto& e : ed) {
      this->add_edge(e);
    }
  }

  /// Time Complexity O(n^2) (create vector n^n)
  explicit AMG(std::vector<Vertex> edges) {
    for (const auto& e : edges) {
      this->add_vertex(e);
    }
  }

  /// Time Complexcity O(n)
  void add_vertex(const Vertex& v) override {
    const auto it = vertex_.find(v.id);
    if (it != vertex_.end()) {
      return;
    }

    // insert new vertex to vertex map
    const auto id = v.id;
    const auto idx = matrix_.size();
    vertex_.insert({id, idx});

    // update matrix
    // insert new colum
    for (auto& r : matrix_) {
      r.emplace_back(0);
    }

    // insert new row
    matrix_.emplace_back(idx + 1, 0);
  };

  /// Time Complexcity O(n^2)
  void remove_vertex(const Vertex& v) override {
    const auto it = vertex_.find(v.id);
    if (it == vertex_.end()) {
      return;  // nothing to remove
    }
    const auto idx = it->second;

    // erase the row
    matrix_.erase(matrix_.begin() + idx);

    // erase the column
    for (auto& r : matrix_) {
      r.erase(r.begin() + idx);
    }

    // update vertex_ map : remove & shift down idx
    vertex_.erase(it);
    for (auto& [id, n_idx] : vertex_) {
      if (n_idx > idx) {
        --n_idx;
      }
    }
  }

  /// Time Complexcity O(1)
  void add_edge(const std::pair<Vertex, Vertex>& edge) override {
    add_vertex(edge.first);
    add_vertex(edge.second);

    const auto i = vertex_.find(edge.first.id);
    const auto j = vertex_.find(edge.second.id);
    matrix_[i->second][j->second] = 1;
    matrix_[j->second][i->second] = 1;
  };

  /// Time Complexcity O(1)
  void remove_edge(const std::pair<Vertex, Vertex>& edge) override {
    const auto i = vertex_.find(edge.first.id);
    const auto j = vertex_.find(edge.second.id);
    if (j != vertex_.end() && j != vertex_.end()) {
      matrix_[i->second][j->second] = 0;
      matrix_[j->second][i->second] = 0;
    }
  }

  friend std::ostream& operator<<(std::ostream& out, const AMG& graph) {
    out << "Adjacency Matrix Graph\n";
    // Build index -> vertex ID mapping
    std::vector<int> ids(graph.vertex_.size());

    for (const auto& [id, idx] : graph.vertex_) {
      ids[idx] = id;
    }

    // Print column headers
    out << "    ";
    for (int id : ids) {
      out << std::setw(3) << id;
    }
    out << '\n';

    // Print matrix rows
    for (size_t i = 0; i < graph.matrix_.size(); ++i) {
      out << std::setw(3) << ids[i] << " ";

      for (int value : graph.matrix_[i]) {
        out << std::setw(3) << value;
      }
      out << '\n';
    }

    return out;
  }

 private:
  // Map each vertex id to its corresponding matrix inde
  std::unordered_map<int, int> vertex_;

  // Adjacency matrix
  std::vector<std::vector<int>> matrix_;
};

/// @brief Adjacency List Graph
class ALG : public IGraph {
 public:
  explicit ALG(std::vector<std::pair<Vertex, Vertex>> ed) {
    for (const auto& e : ed) {
      this->add_edge(e);
    }
  }

  /// O(m+n)
  /// m : edges
  /// n: vertex
  explicit ALG(std::vector<Vertex> edges) {
    for (const auto& e : edges) {
      this->add_vertex(e);
    }
  }

  /// Time Complexcity O(1)
  void add_vertex(const Vertex& v) override {
    const auto it = vertex_.find(v.id);
    if (it != vertex_.end()) {
      return;
    }

    const size_t idx = list_.size();
    const int id = v.id;
    vertex_.insert({id, idx});

    list_.emplace_back();
  }

  void remove_vertex(const Vertex& v) override {
    const auto it = vertex_.find(v.id);
    if (it == vertex_.end()) {
      return;
    }

    const size_t idx = it->second;

    list_.erase(list_.begin() + idx);  // O(n)

    // O(m+n)
    for (auto& r : list_) {
      r.remove(v.id);
    }

    // update vertex_
    vertex_.erase(it);
    for (auto& [id, n_idx] : vertex_) {
      if (n_idx > idx) {
        --n_idx;
      }
    }
  }

  /// Time Complexcity O(1)
  void add_edge(const std::pair<Vertex, Vertex>& edge) override {
    add_vertex(edge.first);
    add_vertex(edge.second);

    const auto f = edge.first.id;
    const auto s = edge.second.id;
    auto& lf = list_.at(vertex_.at(f));
    auto& ls = list_.at(vertex_.at(s));

    // edge already exist
    for (const auto& e : lf) {
      if (e == s) {
        return;
      }
    }

    lf.emplace_front(s);
    ls.emplace_front(f);
  };

  /// Time Complexity O(m)
  void remove_edge(const std::pair<Vertex, Vertex>& edge) override {
    const auto f = vertex_.find(edge.first.id);
    const auto s = vertex_.find(edge.second.id);
    if (f == vertex_.end() || s == vertex_.end()) {
      return;
    }

    auto& lf = list_.at(f->second);
    lf.remove(s->first);

    auto& ls = list_.at(s->second);
    ls.remove(f->first);
  }

  friend std::ostream& operator<<(std::ostream& out, const ALG& graph) {
    out << "Adjacency List Graph\n";

    // index -> vertex id
    std::vector<int> ids(graph.vertex_.size());
    for (const auto& [id, idx] : graph.vertex_) {
      ids[idx] = id;
    }

    for (size_t i = 0; i < graph.list_.size(); ++i) {
      out << ids[i] << ":";

      auto copy = graph.list_[i];
      copy.reverse();  // push_front stores newest first; restore insertion order
      for (const auto e : copy) {
        out << ' ' << e;
      }
      out << '\n';
    }

    return out;
  }

  /// Time complexity: O(V+E)
  /// Space complexity: O(V)
  std::vector<int> bfs(const Vertex& start) const {
    std::vector<int> res;  // traversal order

    // vertices wating to be visited
    // FIFO - near to far order
    std::queue<int> queue;
    queue.push(start.id);

    // vertcies already queued
    std::unordered_set<int> visited{start.id};

    while (!queue.empty()) {
      const auto v = queue.front();
      queue.pop();

      res.push_back(v);

      // find the adjacent vertexes
      for (const auto av : list_.at(vertex_.at(v))) {
        if (visited.contains(av)) {
          continue;  // already visited
        }
        queue.push(av);
        visited.emplace(av);
      }
    }

    return res;
  };

  /// Time complexity: O(V+E)
  /// Space complexity: O(V)
  std::vector<int> dfs(const Vertex& start) const {
    std::vector<int> res;  // traversal order

    // vertcies already queued
    std::unordered_set<int> visited{start.id};

    dfs_r(visited, res, start);

    return res;
  };

  /// Time complexity: O(V+E)
  /// Space complexity: O(V)
  void dfs_r(std::unordered_set<int>& visited, std::vector<int>& res,
             const Vertex& vet) const {
    res.push_back(vet.id);
    visited.emplace(vet.id);

    for (const auto av : list_.at(vertex_.at(vet.id))) {
      if (visited.contains(av)) {
        continue;
      }

      dfs_r(visited, res, av);
    }
  }

 private:
  // Map each vertex id to its corresponding vector index
  std::unordered_map<int, int> vertex_;
  std::vector<std::forward_list<int>> list_;
};

bool validPath(std::vector<std::vector<int>>& edges, int source,
               int destination) {
  // BFS
  std::queue<int> queue;
  queue.push(source);

  std::unordered_set<int> visited;
  visited.emplace(source);

  while (!queue.empty()) {
    auto av = queue.front();
    queue.pop();

    if (av == destination) {
      return true;
    }

    for (auto& edge : edges) {
      if (visited.contains(av)) {
        continue;
      }
      if (edge[0] == av) {
        queue.push(edge[1]);
      }

      if (edge[1] == av) {
        queue.push(edge[0]);
      }
    }
    visited.emplace(av);
  }

  return false;
}
}  // namespace

HARNESS_BYTE("Graph", "") {
  LOG_SECTION("Graph\n");
  std::vector<std::vector<int>> edges = {{0, 1}, {1, 2}, {2, 0}};
  auto status = validPath(edges, 0, 2);
  (void)status;

  std::vector<std::pair<Vertex, Vertex>> edge_pairs = {{1, 3}, {1, 5}, {3, 2},
                                                       {2, 5}, {2, 4}, {5, 4}};

  AMG m_graph(edge_pairs);
  ALG l_graph(edge_pairs);

  std::cout << m_graph;
  std::cout << l_graph;

  auto traversal_bfs = l_graph.bfs({1});
  std::cout << "BFS(1): ";
  for (auto e : traversal_bfs) {
    std::cout << e << " ";
  }
  std::cout << std::endl;

  auto traversal_dfs = l_graph.dfs({1});
  std::cout << "DFS(1): ";
  for (auto e : traversal_dfs) {
    std::cout << e << " ";
  }
  std::cout << std::endl;

  m_graph.remove_edge({1, 3});
  l_graph.remove_edge({1, 3});
  std::cout << m_graph;
  std::cout << l_graph;

  m_graph.remove_vertex(1);
  l_graph.remove_vertex(1);
  std::cout << m_graph;
  std::cout << l_graph;
}