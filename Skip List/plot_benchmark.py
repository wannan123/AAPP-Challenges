import json
import matplotlib.pyplot as plt
import numpy as np
from collections import defaultdict

def main():
    # 1. 读取 Google Benchmark 生成的 JSON 文件
    try:
        with open('results.json', 'r') as f:
            data = json.load(f)
    except FileNotFoundError:
        print("未找到 results.json,请确保已运行 make bench")
        return

    # raw_data 结构: { 'BM_Search': { 1024: [time1, time2, time3], 4096: [...] } }
    raw_data = defaultdict(lambda: defaultdict(list))

    # 2. 解析 JSON 数据
    for bench in data['benchmarks']:
        name = bench['name']
        
        # 跳过 Google Benchmark 自动生成的拟合总结行
        if name.endswith('_BigO') or name.endswith('_RMS'):
            continue
            
        # 名称格式例如: BM_Search/1024/101
        parts = name.split('/')
        bench_name = parts[0]
        size_n = int(parts[1])
        
        # 提取真实执行时间 (单位：纳秒 ns)
        real_time = bench['real_time']
        raw_data[bench_name][size_n].append(real_time)

    # 3. 将不同种子的时间取平均值
    avg_data = {}
    for bench_name, n_dict in raw_data.items():
        avg_data[bench_name] = {}
        for size_n, times in n_dict.items():
            avg_data[bench_name][size_n] = np.mean(times)

    # 4. 绘制多面板图 (Multipanel Figure)
    # 设置图形大小与高分辨率，方便直接贴入 PDF 报告
    fig, axes = plt.subplots(1, 2, figsize=(12, 5), dpi=150)

    # ---------------------------------------------------------
    # 面板 1：结构化操作的 O(log N) 缩放趋势 (半对数坐标系)
    # ---------------------------------------------------------
    ax1 = axes[0]
    structural_kernels = ['BM_Search', 'BM_Insert', 'BM_OrderedUnion', 'BM_Split_Structural']
    markers = ['o', 's', '^', 'D']
    
    for bench_name, marker in zip(structural_kernels, markers):
        if bench_name in avg_data:
            sizes = sorted(avg_data[bench_name].keys())
            times = [avg_data[bench_name][n] for n in sizes]
            label_name = bench_name.replace('BM_', '').replace('_Structural', '')
            ax1.plot(sizes, times, marker=marker, linewidth=2, label=label_name)

    # X轴采用以2为底的对数刻度，如果复杂度是 O(log N)，线条将呈现直线
    ax1.set_xscale('log', base=2)
    ax1.set_xlabel('Input Size N (Log Scale)', fontsize=11)
    ax1.set_ylabel('Real Time (ns)', fontsize=11)
    ax1.set_title('Structural Kernels Scaling Expected: $O(\log N)$', fontsize=12)
    ax1.grid(True, which="both", ls="--", alpha=0.6)
    ax1.legend()

    # ---------------------------------------------------------
    # 面板 2：3分题核心要求 - 结构化切分 vs 重建切分 (双对数坐标系)
    # ---------------------------------------------------------
    ax2 = axes[1]
    compare_kernels = ['BM_Split_Structural', 'BM_Split_Rebuilding']
    compare_colors = ['green', 'red']
    
    for bench_name, color in zip(compare_kernels, compare_colors):
        if bench_name in avg_data:
            sizes = sorted(avg_data[bench_name].keys())
            times = [avg_data[bench_name][n] for n in sizes]
            label_name = bench_name.replace('BM_', '')
            ax2.plot(sizes, times, marker='o', color=color, linewidth=2, label=label_name)

    # 这里必须使用双对数坐标系，否则 rebuilding 的巨大耗时会把 structural 压成贴在X轴上的一条平线
    ax2.set_xscale('log', base=2)
    ax2.set_yscale('log', base=10)
    ax2.set_xlabel('Input Size N (Log Scale)', fontsize=11)
    ax2.set_ylabel('Real Time (ns) - Log Scale', fontsize=11)
    ax2.set_title('Structural vs Rebuilding Baseline', fontsize=12)
    ax2.grid(True, which="both", ls="--", alpha=0.6)
    ax2.legend()

    # 5. 调整布局并保存图片
    plt.tight_layout()
    output_filename = 'scaling_results.png'
    plt.savefig(output_filename, bbox_inches='tight')
    print(f"绘图完成！图片已保存为 {output_filename}")
    
    # 尝试在屏幕上显示图片
    plt.show()

if __name__ == '__main__':
    main()