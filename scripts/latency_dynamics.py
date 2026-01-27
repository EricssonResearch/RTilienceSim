#!/usr/bin/env python3
"""Visualize system dynamics leading to high-latency flows.

Shows what happens at each node/instance level around a specific flow,
including queue buildup, failures, state delays, and other dynamics.
"""

import sys
import numpy as np
import matplotlib.pyplot as plt
from matplotlib.gridspec import GridSpec
import pickle
import subprocess
import tempfile
import os

def load_trace_data(pickle_file):
    """Load preprocessed trace data."""
    with open(pickle_file, 'rb') as f:
        data = pickle.load(f)
    return data

def get_flow_context(npdata, flow_indices):
    """Get all events in time window around a specific flow.
    
    Time window goes back to capture all flows already in the system when target flow arrives,
    and extends 10% of target flow's e2e latency after it completes.
    """
    flow_start = np.nanmin(npdata['arrival_time'][flow_indices])
    flow_end = np.nanmax([
        np.nanmax(npdata['arrival_time'][flow_indices] + npdata['end_time'][flow_indices]),
        np.nanmax(npdata['arrival_time'][flow_indices] + npdata['fail_time'][flow_indices]),
        np.nanmax(npdata['arrival_time'][flow_indices] + npdata['drop_time'][flow_indices])
    ])
    
    e2e_latency = flow_end - flow_start
    
    # Find all flows that are in the system when target flow arrives
    # (arrived before flow_start and haven't completed yet)
    arrival_times = npdata['arrival_time']
    end_times = np.nanmax(np.column_stack([
        arrival_times + npdata['end_time'],
        arrival_times + npdata['fail_time'],
        arrival_times + npdata['drop_time']
    ]), axis=1)
    
    # Flows that overlap with target flow's arrival
    overlapping_mask = (arrival_times < flow_start) & (end_times > flow_start)
    
    if np.any(overlapping_mask):
        # Go back to earliest arrival of overlapping flows
        time_min = np.min(arrival_times[overlapping_mask])
    else:
        # No overlapping flows, just go back a bit
        time_min = flow_start - e2e_latency * 0.1
    
    # Extend 10% of e2e latency after flow completes
    time_max = flow_end + e2e_latency * 0.1
    
    context_mask = (arrival_times >= time_min) & (arrival_times <= time_max)
    context_indices = np.where(context_mask)[0]
    
    return context_indices, flow_start, flow_end, time_min, time_max

def plot_node_timeline(ax, npdata, node_name, context_indices, flow_indices, time_min, time_max):
    """Plot timeline for a specific node showing all instances and the target flow."""
    # Filter to this node
    node_mask = npdata['name'][context_indices] == node_name
    node_indices = context_indices[node_mask]
    
    if len(node_indices) == 0:
        ax.text(0.5, 0.5, f'No data for {node_name}', ha='center', va='center', transform=ax.transAxes)
        return
    
    # Get unique subnames (instances) and sort numerically if they contain '.'
    subnames = np.unique(npdata['subname'][node_indices])
    
    # Sort numerically by suffix after '.' if present
    if len(subnames) > 0 and '.' in str(subnames[0]):
        subnames = sorted(subnames, key=lambda x: int(x.split('.')[-1]) if '.' in x and x.split('.')[-1].isdigit() else 0, reverse=True)
    
    # Plot each instance
    for i, subname in enumerate(subnames):
        subname_mask = npdata['subname'][node_indices] == subname
        sub_indices = node_indices[subname_mask]
        
        y_pos = i
        
        for idx in sub_indices:
            arrival = npdata['arrival_time'][idx]
            is_target_flow = idx in flow_indices
            
            # Determine end time and color
            if not np.isnan(npdata['end_time'][idx]):
                # Success: skip queue time
                if not np.isnan(npdata['get_state_time'][idx]):
                    start = arrival + npdata['get_state_time'][idx]
                elif not np.isnan(npdata['exec_start_time'][idx]):
                    start = arrival + npdata['exec_start_time'][idx]
                else:
                    continue
                end = arrival + npdata['end_time'][idx]
                color = 'darkgreen' if is_target_flow else 'lightgreen'
            elif not np.isnan(npdata['fail_time'][idx]):
                # Fail: include from arrival (can fail during queue)
                start = arrival
                end = arrival + npdata['fail_time'][idx]
                color = 'darkred' if is_target_flow else 'lightcoral'
            elif not np.isnan(npdata['drop_time'][idx]):
                # Drop: include from arrival (can drop during queue)
                start = arrival
                end = arrival + npdata['drop_time'][idx]
                color = 'darkorange' if is_target_flow else 'orange'
            else:
                continue
            
            duration = end - start
            if duration <= 0:
                continue
            
            # Draw bar
            linewidth = 3 if is_target_flow else 0
            ax.barh(y_pos, duration, left=start, height=0.8, 
                   color=color, alpha=0.7, linewidth=linewidth, edgecolor='black' if is_target_flow else 'none')
            
            # Annotate resend number if > 0
            resend = npdata['resend'][idx]
            if resend > 0:
                ax.text(start + duration/2, y_pos, 'o', 
                       ha='center', va='center', fontsize=6, fontweight='bold', color='grey')
    
    ax.set_yticks(range(len(subnames)))
    ax.set_yticklabels(subnames, fontsize=8)
    ax.set_xlim(time_min, time_max)
    ax.set_xlabel('Time', fontsize=8)
    ax.set_title(f'{node_name}', fontsize=10, fontweight='bold')
    ax.grid(axis='x', alpha=0.3)

def plot_node_metrics(ax, npdata, node_name, context_indices, flow_indices, time_min, time_max, metric='queue'):
    """Plot time-series metrics for a node (queue length, exec time, failures, state ops)."""
    node_mask = npdata['name'][context_indices] == node_name
    node_indices = context_indices[node_mask]
    
    if len(node_indices) == 0:
        return
    
    arrivals = npdata['arrival_time'][node_indices]
    
    # Identify target flow points in this node
    target_mask = np.isin(node_indices, flow_indices)
    
    if metric == 'queue':
        # Use get_state_time, fallback to exec_start_time if nan
        get_state_raw = npdata['get_state_time'][node_indices]
        exec_start_raw = npdata['exec_start_time'][node_indices]
        values = np.where(np.isnan(get_state_raw), exec_start_raw, get_state_raw)
        ylabel = 'Queue Time'
        color = 'blue'
    elif metric == 'exec':
        values = npdata['exec_stop_time'][node_indices] - npdata['exec_start_time'][node_indices]
        ylabel = 'Exec Time'
        color = 'purple'
    elif metric == 'state':
        # State get + set times
        get_times = npdata['exec_start_time'][node_indices] - npdata['get_state_time'][node_indices]
        set_times = npdata['end_time'][node_indices] - npdata['set_state_time'][node_indices]
        # Plot both state ops
        sort_idx = np.argsort(arrivals)
        arrivals_sorted = arrivals[sort_idx]
        get_sorted = get_times[sort_idx]
        set_sorted = set_times[sort_idx]
        target_sorted = target_mask[sort_idx]
        
        window = min(10, len(arrivals) // 5)
        if window > 0:
            # Filter out NaN values for moving average
            valid_mask = ~np.isnan(get_sorted)
            if np.any(valid_mask):
                get_ma = np.convolve(get_sorted[valid_mask], np.ones(window)/window, mode='valid')
                arrivals_get_ma = arrivals_sorted[valid_mask][window-1:]
                ax.plot(arrivals_get_ma, get_ma, color='cyan', linewidth=1.5, label='Get State', alpha=0.7)
            ax.scatter(arrivals_sorted[valid_mask], get_sorted[valid_mask], alpha=0.3, s=10, color='cyan')
            
            valid_mask = ~np.isnan(set_sorted)
            if np.any(valid_mask):
                set_ma = np.convolve(set_sorted[valid_mask], np.ones(window)/window, mode='valid')
                arrivals_set_ma = arrivals_sorted[valid_mask][window-1:]
                ax.plot(arrivals_set_ma, set_ma, color='magenta', linewidth=1.5, label='Set State', alpha=0.7)
            ax.scatter(arrivals_sorted[valid_mask], set_sorted[valid_mask], alpha=0.3, s=10, color='magenta')
            
            # Highlight target flow points
            target_get_mask = target_sorted & ~np.isnan(get_sorted)
            target_set_mask = target_sorted & ~np.isnan(set_sorted)
            ax.scatter(arrivals_sorted[target_get_mask], get_sorted[target_get_mask], 
                      s=80, color='cyan', edgecolor='black', linewidth=2, zorder=10)
            ax.scatter(arrivals_sorted[target_set_mask], set_sorted[target_set_mask], 
                      s=80, color='magenta', edgecolor='black', linewidth=2, zorder=10)
            ax.legend(fontsize=7, loc='upper right')
        
        ax.set_xlim(time_min, time_max)
        ax.set_ylabel('State Time', fontsize=8)
        ax.grid(alpha=0.3)
        ax.set_title(f'{node_name}', fontsize=10, fontweight='bold')
        return
   
   # Queue and exec plots

    # Sort by arrival time
    sort_idx = np.argsort(arrivals)
    arrivals = arrivals[sort_idx]
    values = values[sort_idx]
    target_sorted = target_mask[sort_idx]
    
    # Moving average
    window = min(10, len(values) // 5)
    if window > 0:
        # Filter out NaN values for moving average
        valid_mask = ~np.isnan(values)
        if np.any(valid_mask):
            values_ma = np.convolve(values[valid_mask], np.ones(window)/window, mode='valid')
            arrivals_ma = arrivals[valid_mask][window-1:]
            ax.plot(arrivals_ma, values_ma, color=color, linewidth=1.5, alpha=0.7)
        ax.scatter(arrivals[valid_mask], values[valid_mask], alpha=0.3, s=10, color=color)
        # Highlight target flow points
        target_valid_mask = target_sorted & valid_mask
        ax.scatter(arrivals[target_valid_mask], values[target_valid_mask], 
                    s=80, color=color, edgecolor='black', linewidth=2, zorder=10)
    
    ax.set_xlim(time_min, time_max)
    ax.set_ylabel(ylabel, fontsize=8)
    ax.grid(alpha=0.3)
    ax.set_title(f'{node_name}', fontsize=10, fontweight='bold')


def visualize_flow_dynamics(pickle_file, flow_id, pkt_id):
    """Create comprehensive visualization of flow dynamics."""
    # Load data
    data = load_trace_data(pickle_file)
    npdata = data['npdata']
    flow_ids = data['flow_ids']
    pkt_ids = data['pkt_ids']
    all_indices = data['all_indices']
    names = data['names']
    
    # Find target flow
    flow_mask = (flow_ids == flow_id) & (pkt_ids == pkt_id)
    if not np.any(flow_mask):
        print(f"Error: Flow {flow_id}:{pkt_id} not found")
        return
    
    flow_idx = np.where(flow_mask)[0][0]
    flow_indices = all_indices[flow_idx]
    
    # Get context
    context_indices, flow_start, flow_end, time_min, time_max = get_flow_context(npdata, flow_indices)
    
    # Get unique nodes in flow
    flow_nodes = np.unique(npdata['name'][flow_indices])
    n_nodes = len(flow_nodes)
    
    # Create figure
    fig = plt.figure(figsize=(20, 3*n_nodes + 0.5))
    gs = GridSpec(n_nodes + 1, 4, figure=fig, height_ratios=[3]*n_nodes + [0.3], hspace=0.4, wspace=0.3)
    
    # Title
    # e2e_latency = flow_end - flow_start
    # fig.suptitle(f'Flow F{flow_id}_P{pkt_id} - E2E: {e2e_latency:.1f} - Window: [{time_min:.1f}, {time_max:.1f}]', 
    #             fontsize=12, fontweight='bold')
    
    # Per-node rows
    for i, node_name in enumerate(flow_nodes):
        # Timeline
        ax_timeline = fig.add_subplot(gs[i, 0])
        plot_node_timeline(ax_timeline, npdata, node_name, context_indices, flow_indices, time_min, time_max)
        
        # Queue metric
        ax_queue = fig.add_subplot(gs[i, 1])
        plot_node_metrics(ax_queue, npdata, node_name, context_indices, flow_indices, time_min, time_max, 'queue')
        
        # State get/set
        ax_state = fig.add_subplot(gs[i, 2])
        plot_node_metrics(ax_state, npdata, node_name, context_indices, flow_indices, time_min, time_max, 'state')
        
        # Exec time
        ax_exec = fig.add_subplot(gs[i, 3])
        plot_node_metrics(ax_exec, npdata, node_name, context_indices, flow_indices, time_min, time_max, 'exec')
    
    # Add legend at bottom
    from matplotlib.patches import Patch
    ax_legend = fig.add_subplot(gs[n_nodes, :])
    ax_legend.axis('off')
    legend_elements = [
        Patch(facecolor='lightgreen', alpha=0.7, label='Success'),
        Patch(facecolor='darkgreen', alpha=0.7, label='Success (target flow)'),
        Patch(facecolor='lightcoral', alpha=0.7, label='Failure'),
        Patch(facecolor='darkred', alpha=0.7, label='Failure (target flow)'),
        Patch(facecolor='orange', alpha=0.7, label='Drop'),
        Patch(facecolor='darkorange', alpha=0.7, label='Drop (target flow)')
    ]
    ax_legend.legend(handles=legend_elements, loc='lower left', ncol=6, frameon=False, fontsize=10)
    
    # plt.tight_layout(rect=[0, 0, 1, 0.98])
    plt.show()

if __name__ == "__main__":
    if len(sys.argv) < 4:
        print("Usage: python latency_dynamics.py <pickle_file> <flow_id> <pkt_id>")
        print("  Visualize system dynamics around a specific high-latency flow")
        print("  Use timing_packet.py to identify interesting flows first and generate pickle_file")
        sys.exit(1)
    
    pickle_file = sys.argv[1]
    flow_id = int(sys.argv[2])
    pkt_id = int(sys.argv[3])
        
    visualize_flow_dynamics(pickle_file, flow_id, pkt_id)
