pragma once
// ============================================================================
//  Planner.h —— 成员 B：单智能体路径规划（A* / JPS）
//
//  只依赖成员 A 的冻结接口：
//      Types.h   Vec2 / Path / kDirs4 / kDirs8 / octile / manhattan
//      Grid.h    passable(p) / moveCost(a,b)（含地形倍率与防穿墙角）
//  不重复定义任何公共类型，也不直接访问 Grid 内部数组。
//
//  给成员 C 的用法：
//      mapf::PlannerOptions opt;              // 默认 4 邻域
//      mapf::AStarPlanner planner(grid, opt);
//      Path p = planner.findPath(start, goal); // p.valid 为 false 表示无解
//      // 需要统计时传第三个参数：
//      mapf::PlanStats stats;
//      p = planner.findPath(start, goal, &stats);
//
//  返回的 Path：
//      points[0]     = 起点
//      points.back() = 终点
//      cost          = 按 Grid::moveCost 累加的总代价
//      startTick     = 0（静态规划；重规划由 C 填）
//      valid         = 是否找到路径
// ============================================================================

#include <cstddef>
#include <string>

#include "Grid.h"
#include "Types.h"

namespace mapf {

// 运行统计：答辩时用来对比 A* / JPS 的搜索效率
struct PlanStats {
    std::size_t expandedNodes = 0;   // 从 open 表取出并展开的节点数
    std::size_t generatedNodes = 0;  // 进入 open 表的节点数
    double      elapsedMs = 0.0;     // 规划耗时（毫秒）
    std::string note;                // 附加说明（例如 JPS 因地形回退到 A*）
};

struct PlannerOptions {
    bool   allowDiagonal = false;    // false = 4 邻域（MAPF 仿真默认）
    double heuristicWeight = 1.0;    // 1.0 = 最优；>1 = 加权 A*（更快，可能次优）
};

// ---------------------------------------------------------------------------
// A*：f(n) = g(n) + h(n)，h 取 Grid 无关的曼哈顿 / octile 距离（可采纳）
// 支持全部地形（草地 ×2、沼泽 ×5），代价全部来自 Grid::moveCost。
// ---------------------------------------------------------------------------
class AStarPlanner {
public:
    explicit AStarPlanner(const Grid& grid, PlannerOptions options = PlannerOptions());

    // 无解时返回 valid == false、points 为空的 Path（不抛异常）
    Path findPath(const Vec2& start, const Vec2& goal, PlanStats* stats = nullptr) const;

private:
    const Grid& grid_;
    PlannerOptions options_;
};

// ---------------------------------------------------------------------------
// JPS：8 邻域跳点搜索。
//
// 【适用条件】只适用于地形代价一致（空地 / 墙）的规则网格 —— 这也是 JPS
// 原始论文的假设。Grid 里一旦出现草地 / 沼泽，不同路线的单位代价不同，
// "只在地形转折处转向"的跳点假设不再成立，JPS 可能给出次优解。
// 因此本实现检测到非空地地形时会回退到 8 邻域 A*，并在 stats->note 中说明，
// 保证成员 C 拿到的永远是满足 moveCost 规则的最优路径。
//
// 实现方式：先按经典 JPS 的"允许贴角"模型求最优路径，再逐格用
// Grid::moveCost 复核。若路径合法，它在禁止贴角模型下也一定最优
// （允许更多移动的最优解不会更差，而这条路径本身合法）；
// 若路径含有贴角，则回退 8 邻域 A*。因此调用方拿到的永远合法且最优。
// ---------------------------------------------------------------------------
class JpsPlanner {
public:
    explicit JpsPlanner(const Grid& grid);

    Path findPath(const Vec2& start, const Vec2& goal, PlanStats* stats = nullptr) const;

private:
    const Grid& grid_;
};

// ---------------------------------------------------------------------------
// 路径校验（验收用）：路径非空、首尾正确、每步 moveCost 合法、
// 累加代价与 path.cost 一致。允许相邻重复点（表示原地等待）。
// ---------------------------------------------------------------------------
bool validatePath(const Grid& grid,
                  const Path& path,
                  const Vec2& start,
                  const Vec2& goal,
                  std::string* error = nullptr);

}  // namespace mapf
