import sys
import numpy as np
import matplotlib.pyplot as plt
from matplotlib import rc
import warnings
import pandas as pd
import pickle

def read_file(file_path):
    # Use pandas for fast reading, filter only lines starting with ##
    df = pd.read_csv(file_path, sep='\s+', header=None, na_values='-',
                     usecols=range(18),  # Only read first 18 columns
                     names=['event', 'name', 'subname', 'flow_id', 'packet_id', 'resend',
                            'arrival_time', 'stateful_time', 'get_state_time', 'queue_time',
                            'exec_start_time', 'exec_stop_time', 'set_state_time', 'end_time',
                            'drop_time', 'fail_time', 'join_time', 'dedup_time'])
    # Filter only rows where event column is '##'
    df = df[df['event'] == '##']
    return df

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: python script.py <file_path> [-n <num_flows>] [-r <start:stop>] [-f <flow_id:pkt_id>] [-l <last_node>] [-s <save_file>] [-L <load_file>] [-d]")
        print("  -n <num_flows>: Number of representative flows to plot (default: 10)")
        print("  -r <start:stop>: Percentage range of latencies to sample from (default: 0:100)")
        print("  -f <flow_id:pkt_id>: Plot only specified flow and packet")
        print("  -l <last_node>: Specify last node name instead of deriving it")
        print("  -s <save_file>: Save processed data to pickle file")
        print("  -L <load_file>: Load processed data from pickle file (skips trace processing)")
        print("  -d: Use diverse clustering-based selection instead of uniform sampling")
        sys.exit(1)
    
    # Parse optional arguments
    n_flows = 10
    range_start = 0.0
    range_stop = 1.0
    specific_flow = None
    last_node_override = None
    trace_files = []
    save_file = None
    load_file = None
    use_diverse = False
    
    i = 1
    while i < len(sys.argv):
        if sys.argv[i] == '-n' and i + 1 < len(sys.argv):
            n_flows = int(sys.argv[i + 1])
            i += 2
        elif sys.argv[i] == '-r' and i + 1 < len(sys.argv):
            parts = sys.argv[i + 1].split(':')
            range_start = float(parts[0]) / 100.0
            range_stop = float(parts[1]) / 100.0
            i += 2
        elif sys.argv[i] == '-f' and i + 1 < len(sys.argv):
            parts = sys.argv[i + 1].split(':')
            specific_flow = (int(parts[0]), int(parts[1]))
            i += 2
        elif sys.argv[i] == '-l' and i + 1 < len(sys.argv):
            last_node_override = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == '-s' and i + 1 < len(sys.argv):
            save_file = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == '-L' and i + 1 < len(sys.argv):
            load_file = sys.argv[i + 1]
            i += 2
        elif sys.argv[i] == '-d':
            use_diverse = True
            i += 1
        else:
            trace_files.append(sys.argv[i])
            i += 1
    
    if load_file:
        # Load preprocessed data
        print(f"Loading data from {load_file}...")
        with open(load_file, 'rb') as f:
            data = pickle.load(f)
        npdata = data['npdata']
        flow_ids = data['flow_ids']
        pkt_ids = data['pkt_ids']
        resends = data['resends']
        e2e_latencies = data['e2e_latencies']
        get_states = data['get_states']
        execs = data['execs']
        queues = data['queues']
        n_fails_arr = data['n_fails_arr']
        n_drops_arr = data['n_drops_arr']
        all_indices = data['all_indices']
        subnames = data['subnames']
        names = data['names']
        print(subnames, names)
    else:
        if not trace_files:
            print("Error: No trace files specified")
            sys.exit(1)
    
    rc('font', size=6)
    
    if not load_file:
        all_services = []
        for file_nbr, file_path in enumerate(trace_files):
            df = read_file(file_path)
            df = df.sort_values('arrival_time')
            
            # Convert to numpy arrays
            npdata = {col: df[col].values for col in df.columns}
        
        subnames = np.unique(npdata['subname'])
        names = list(np.unique(npdata['name']))
        print(subnames, names)
        
        # Group by (flow_id, packet_id) using vectorized operations
        flow_keys = npdata['flow_id'] * 1000000 + npdata['packet_id']
        unique_keys, inverse, counts = np.unique(flow_keys, return_inverse=True, return_counts=True)
        
        # Pre-compute indices for all flows at once
        sorted_idx = np.argsort(inverse)
        split_points = np.cumsum(counts)[:-1]
        all_indices = np.split(sorted_idx, split_points)
        
        print(f"Processing {len(all_indices)} flows...")
        warnings.filterwarnings('ignore', category=RuntimeWarning)
        
        # Fully vectorized computation using reduceat
        n_total_flows = len(all_indices)
        
        # Create boundaries for reduceat operations
        boundaries = np.concatenate([[0], np.cumsum(counts)])
        
        # Get first index of each flow for flow_id, pkt_id
        first_indices = sorted_idx[boundaries[:-1]]
        flow_ids = npdata['flow_id'][first_indices].astype(np.int32)
        pkt_ids = npdata['packet_id'][first_indices].astype(np.int32)
        
        # Compute per-flow metrics using reduceat
        arrivals_all = npdata['arrival_time'][sorted_idx]
        
        # Min arrival time per flow
        start_times = np.minimum.reduceat(np.where(np.isnan(arrivals_all), np.inf, arrivals_all), boundaries[:-1])
        
        # Max end time per flow - compute all possible end times
        end_times_candidates = np.column_stack([
            arrivals_all + npdata['end_time'][sorted_idx],
            arrivals_all + npdata['drop_time'][sorted_idx],
            arrivals_all + npdata['fail_time'][sorted_idx],
            arrivals_all + npdata['dedup_time'][sorted_idx]
        ])
        end_times_flat = np.nanmax(end_times_candidates, axis=1)
        end_times = np.maximum.reduceat(np.where(np.isnan(end_times_flat), -np.inf, end_times_flat), boundaries[:-1])
        
        # E2E latencies
        e2e_latencies = end_times - start_times
        
        # Resends (max per flow)
        resends = np.maximum.reduceat(npdata['resend'][sorted_idx], boundaries[:-1]).astype(np.int32)
        
        # Get state, exec, queue times (sum per flow)
        get_state_diffs = npdata['exec_start_time'][sorted_idx] - npdata['get_state_time'][sorted_idx]
        get_states = np.add.reduceat(np.nan_to_num(get_state_diffs, 0), boundaries[:-1])
        
        exec_diffs = npdata['exec_stop_time'][sorted_idx] - npdata['exec_start_time'][sorted_idx]
        execs = np.add.reduceat(np.nan_to_num(exec_diffs, 0), boundaries[:-1])
        
        queues = np.add.reduceat(np.nan_to_num(npdata['get_state_time'][sorted_idx], 0), boundaries[:-1])
        
        # Count fails and drops
        fail_mask = ~np.isnan(npdata['fail_time'][sorted_idx])
        n_fails_arr = np.add.reduceat(fail_mask.astype(np.int32), boundaries[:-1])
        
        drop_mask = ~np.isnan(npdata['drop_time'][sorted_idx])
        n_drops_arr = np.add.reduceat(drop_mask.astype(np.int32), boundaries[:-1])
        
        # Filter valid flows (finite e2e_latency and at least one non-nan arrival)
        valid_mask = np.isfinite(e2e_latencies) & (start_times != np.inf)
        
        # Filter to valid flows
        valid_idx = np.where(valid_mask)[0]
        flow_ids = flow_ids[valid_idx]
        pkt_ids = pkt_ids[valid_idx]
        resends = resends[valid_idx]
        e2e_latencies = e2e_latencies[valid_idx]
        get_states = get_states[valid_idx]
        execs = execs[valid_idx]
        queues = queues[valid_idx]
        n_fails_arr = n_fails_arr[valid_idx]
        n_drops_arr = n_drops_arr[valid_idx]
        all_indices = [all_indices[i] for i in valid_idx]
        
        print(f"\nTotal flows (before filtering): {len(flow_ids)}")
        
        # Save processed data if requested
        if save_file:
            print(f"Saving data to {save_file}...")
            with open(save_file, 'wb') as f:
                pickle.dump({
                    'npdata': npdata,
                    'flow_ids': flow_ids,
                    'pkt_ids': pkt_ids,
                    'resends': resends,
                    'e2e_latencies': e2e_latencies,
                    'get_states': get_states,
                    'execs': execs,
                    'queues': queues,
                    'n_fails_arr': n_fails_arr,
                    'n_drops_arr': n_drops_arr,
                    'all_indices': all_indices,
                    'subnames': subnames,
                    'names': names
                }, f)
            print(f"Data saved successfully")
    
    # Continue with filtering and plotting
    if len(flow_ids) > 0:
        # Filter for specific flow if requested
        if specific_flow is not None:
            mask = (flow_ids == specific_flow[0]) & (pkt_ids == specific_flow[1])
            if not np.any(mask):
                print(f"Error: Flow {specific_flow[0]}:{specific_flow[1]} not found")
                sys.exit(1)
            flow_ids = flow_ids[mask]
            pkt_ids = pkt_ids[mask]
            resends = resends[mask]
            e2e_latencies = e2e_latencies[mask]
            get_states = get_states[mask]
            execs = execs[mask]
            queues = queues[mask]
            n_fails_arr = n_fails_arr[mask]
            n_drops_arr = n_drops_arr[mask]
            all_indices = [all_indices[i] for i in np.where(mask)[0]]
            print(f"Filtered to specific flow: F{specific_flow[0]}_P{specific_flow[1]}")
        
        # Determine last node name
        if len(flow_ids) > 0:
            if last_node_override is not None:
                last_node_name = last_node_override
                print(f"Last node name (specified): {last_node_name}")
            else:
                longest_idx = np.argmax(e2e_latencies)
                longest_indices = all_indices[longest_idx]
                last_arrival_idx = longest_indices[np.argmax(npdata['arrival_time'][longest_indices])]
                last_node_name = npdata['name'][last_arrival_idx]
                print(f"Last node name (from longest flow): {last_node_name}")
            
            # Filter flows that have end_time at the last node
            mask = np.array([np.any(~np.isnan(npdata['end_time'][indices][npdata['name'][indices] == last_node_name])) 
                            for indices in all_indices])
            flow_ids = flow_ids[mask]
            pkt_ids = pkt_ids[mask]
            resends = resends[mask]
            e2e_latencies = e2e_latencies[mask]
            get_states = get_states[mask]
            execs = execs[mask]
            queues = queues[mask]
            n_fails_arr = n_fails_arr[mask]
            n_drops_arr = n_drops_arr[mask]
            all_indices = [all_indices[i] for i in np.where(mask)[0]]
        
        print(f"Total flows (after filtering): {len(flow_ids)}")
        
        # Select representative flows (evenly spread across latency range)
        if len(flow_ids) > 0:
            sort_idx = np.argsort(e2e_latencies)
            flow_ids = flow_ids[sort_idx]
            pkt_ids = pkt_ids[sort_idx]
            resends = resends[sort_idx]
            e2e_latencies = e2e_latencies[sort_idx]
            get_states = get_states[sort_idx]
            execs = execs[sort_idx]
            queues = queues[sort_idx]
            n_fails_arr = n_fails_arr[sort_idx]
            n_drops_arr = n_drops_arr[sort_idx]
            all_indices = [all_indices[i] for i in sort_idx]
            
            min_lat = e2e_latencies[0]
            max_lat = e2e_latencies[-1]
            print(f"E2E Latency - Min: {min_lat:.2f}, Median: {np.median(e2e_latencies):.2f}, Max: {max_lat:.2f}")
            
            # Filter flows by latency percentile range
            lat_min_threshold = np.percentile(e2e_latencies, range_start * 100)
            lat_max_threshold = np.percentile(e2e_latencies, range_stop * 100)
            mask = (e2e_latencies >= lat_min_threshold) & (e2e_latencies <= lat_max_threshold)
            
            if not np.any(mask):
                print(f"Warning: No flows in range {range_start*100:.0f}%-{range_stop*100:.0f}%")
                mask = np.ones(len(flow_ids), dtype=bool)
            
            range_flow_ids = flow_ids[mask]
            range_pkt_ids = pkt_ids[mask]
            range_resends = resends[mask]
            range_e2e_latencies = e2e_latencies[mask]
            range_get_states = get_states[mask]
            range_execs = execs[mask]
            range_queues = queues[mask]
            range_n_fails = n_fails_arr[mask]
            range_n_drops = n_drops_arr[mask]
            range_indices_list = [all_indices[i] for i in range(len(all_indices)) if mask[i]]
            
            print(f"Flows in range {range_start*100:.0f}%-{range_stop*100:.0f}% ({lat_min_threshold:.2f}-{lat_max_threshold:.2f}): {len(range_flow_ids)}")
            
            # Select n representative flows from the filtered range
            if use_diverse:
                # Diverse selection using clustering
                from sklearn.cluster import KMeans
                from sklearn.preprocessing import StandardScaler
                
                print("Computing per-node features for clustering...")
                # Build feature matrix: per-node metrics for each flow
                unique_names = np.unique(names)
                n_nodes = len(unique_names)
                feature_matrix = np.zeros((len(range_flow_ids), n_nodes * 6))  # 6 features per node
                
                # Flatten all indices and create mapping
                all_flow_indices = np.concatenate(range_indices_list)
                flow_membership = np.repeat(np.arange(len(range_indices_list)), [len(idx) for idx in range_indices_list])
                
                # Extract data for all indices at once
                names_flat = npdata['name'][all_flow_indices]
                get_state_raw = npdata['get_state_time'][all_flow_indices]
                exec_start_raw = npdata['exec_start_time'][all_flow_indices]
                # Queue time: use get_state_time, fallback to exec_start_time if nan
                queue_times = np.where(np.isnan(get_state_raw), exec_start_raw, get_state_raw)
                get_state_times = npdata['exec_start_time'][all_flow_indices] - npdata['get_state_time'][all_flow_indices]
                exec_times = npdata['exec_stop_time'][all_flow_indices] - npdata['exec_start_time'][all_flow_indices]
                fail_mask = ~np.isnan(npdata['fail_time'][all_flow_indices])
                drop_mask = ~np.isnan(npdata['drop_time'][all_flow_indices])
                resends = npdata['resend'][all_flow_indices]
                
                # Process each node type using vectorized operations
                for node_i, node_name in enumerate(unique_names):
                    node_mask = names_flat == node_name
                    node_indices_in_flat = np.where(node_mask)[0]
                    
                    if len(node_indices_in_flat) == 0:
                        continue
                    
                    # Get flow membership for this node's entries
                    node_flow_membership = flow_membership[node_indices_in_flat]
                    
                    # Sort by flow membership for reduceat
                    sort_idx = np.argsort(node_flow_membership)
                    sorted_flow_ids = node_flow_membership[sort_idx]
                    
                    # Find boundaries for each flow
                    unique_flows, first_idx, counts = np.unique(sorted_flow_ids, return_index=True, return_counts=True)
                    
                    # Extract data for this node
                    node_queue = queue_times[node_indices_in_flat][sort_idx]
                    node_get_state = get_state_times[node_indices_in_flat][sort_idx]
                    node_exec = exec_times[node_indices_in_flat][sort_idx]
                    node_fails = fail_mask[node_indices_in_flat][sort_idx]
                    node_drops = drop_mask[node_indices_in_flat][sort_idx]
                    node_resends = resends[node_indices_in_flat][sort_idx]
                    
                    # Aggregate using reduceat
                    queue_sums = np.add.reduceat(np.nan_to_num(node_queue, 0), first_idx)
                    get_state_sums = np.add.reduceat(np.nan_to_num(node_get_state, 0), first_idx)
                    exec_sums = np.add.reduceat(np.nan_to_num(node_exec, 0), first_idx)
                    fail_counts = np.add.reduceat(node_fails.astype(np.int32), first_idx)
                    drop_counts = np.add.reduceat(node_drops.astype(np.int32), first_idx)
                    resend_maxs = np.maximum.reduceat(node_resends, first_idx)
                    
                    # Assign to feature matrix
                    base_idx = node_i * 6
                    e2e_vals = range_e2e_latencies[unique_flows]
                    valid_e2e = e2e_vals != 0
                    
                    feature_matrix[unique_flows[valid_e2e], base_idx] = queue_sums[valid_e2e] / e2e_vals[valid_e2e]
                    feature_matrix[unique_flows[valid_e2e], base_idx + 1] = get_state_sums[valid_e2e] / e2e_vals[valid_e2e]
                    feature_matrix[unique_flows[valid_e2e], base_idx + 2] = exec_sums[valid_e2e] / e2e_vals[valid_e2e]
                    feature_matrix[unique_flows, base_idx + 3] = fail_counts
                    feature_matrix[unique_flows, base_idx + 4] = drop_counts
                    feature_matrix[unique_flows, base_idx + 5] = resend_maxs
                
                # Standardize features
                scaler = StandardScaler()
                features_scaled = scaler.fit_transform(feature_matrix)
                
                # Cluster flows
                n_clusters = min(n_flows, len(range_flow_ids))
                kmeans = KMeans(n_clusters=n_clusters, random_state=42, n_init=10)
                cluster_labels = kmeans.fit_predict(features_scaled)
                
                print(f"Clustered into {n_clusters} groups")
                
                # Select 1 center + 1 extreme from each cluster (or just center if n_flows is small)
                repr_idx = []
                for cluster_id in range(n_clusters):
                    cluster_mask = cluster_labels == cluster_id
                    cluster_indices = np.where(cluster_mask)[0]
                    
                    if len(cluster_indices) == 0:
                        continue
                    
                    # Find closest to center
                    center = kmeans.cluster_centers_[cluster_id]
                    distances = np.linalg.norm(features_scaled[cluster_indices] - center, axis=1)
                    center_idx = cluster_indices[np.argmin(distances)]
                    repr_idx.append(center_idx)
                    
                    # Find most extreme (highest e2e latency in cluster)
                    if len(cluster_indices) > 1 and len(repr_idx) < n_flows:
                        extreme_idx = cluster_indices[np.argmax(range_e2e_latencies[cluster_indices])]
                        if extreme_idx != center_idx:
                            repr_idx.append(extreme_idx)
                
                repr_idx = np.array(repr_idx[:n_flows])
                n_repr = len(repr_idx)
                print(f"Selected {n_repr} diverse flows (center + extreme from each cluster)")
            else:
                # Original uniform sampling
                n_repr = min(n_flows, len(range_flow_ids))
                repr_idx = np.linspace(0, len(range_flow_ids)-1, n_repr, dtype=int)
                print(f"Selected {len(repr_idx)} representative flows from range")

            # Print trace data for selected flows
            print("\n=== Trace data for selected representative flows ===")
            for i in repr_idx:
                print(f"\nFlow F{range_flow_ids[i]}_P{range_pkt_ids[i]} (E2E latency: {range_e2e_latencies[i]:.2f})")
                print(f"  {'name':<8} {'subname':<8} {'resend':<6} {'arrival':<10} {'get_st':<8} {'exec_st':<8} {'exec_end':<8} {'set_st':<8} {'end':<8} {'drop':<8} {'fail':<8}")
                for idx in range_indices_list[i]:
                    print(f"  {npdata['name'][idx]:<8} {npdata['subname'][idx]:<8} {npdata['resend'][idx]:<6} "
                          f"{npdata['arrival_time'][idx]:<10.2f} {npdata['get_state_time'][idx]:<8.0f} "
                          f"{npdata['exec_start_time'][idx]:<8.0f} {npdata['exec_stop_time'][idx]:<8.0f} "
                          f"{npdata['set_state_time'][idx]:<8.0f} {npdata['end_time'][idx]:<8.0f} "
                          f"{npdata['drop_time'][idx]:<8.0f} {npdata['fail_time'][idx]:<8.0f}")
            print("\n" + "="*80 + "\n")
            
            # Plot representative flows - single timeline plot
            fig, ax = plt.subplots(1, 1, figsize=(14, 10))
            
            labels = ['queue', 'get state', 'exec', 'set state', 'failed exec', 'drop']
            colors = ['yellowgreen', 'blueviolet', 'fuchsia', 'violet', 'red', 'orange']
            
            # Plot in reverse order (shortest at top)
            for plot_i, i in enumerate(reversed(repr_idx)):
                indices = range_indices_list[i]
                flow_start = np.nanmin(npdata['arrival_time'][indices])
                y_pos = plot_i * 1.5
                
                sorted_indices = sorted(indices, key=lambda idx: npdata['arrival_time'][idx])
                bar_height = 0.2
                n_bars = len(sorted_indices)
                
                # Group by node name to detect timeouts between resends
                node_groups = {}
                for idx in sorted_indices:
                    name = npdata['name'][idx]
                    if name not in node_groups:
                        node_groups[name] = []
                    node_groups[name].append(idx)
                
                for bar_idx, idx in enumerate(sorted_indices):
                    subname = npdata['subname'][idx]
                    name = npdata['name'][idx]
                    resend = npdata['resend'][idx]
                    rel_arrival = npdata['arrival_time'][idx] - flow_start
                    y_offset = y_pos + (bar_idx - n_bars/2 + 0.5) * bar_height
                    
                    ax.text(rel_arrival, y_offset, f"{subname} R{resend}", ha='left', va='center', fontsize=7)
                    
                    # Draw timeout box if this is resend=1 and there's a resend=0 for same node
                    if resend == 1 and name in node_groups:
                        prev_instances = [i for i in node_groups[name] if npdata['resend'][i] == 0]
                        if prev_instances:
                            prev_idx = prev_instances[0]
                            prev_end = None
                            if not np.isnan(npdata['end_time'][prev_idx]):
                                prev_end = npdata['arrival_time'][prev_idx] - flow_start + npdata['end_time'][prev_idx]
                            elif not np.isnan(npdata['fail_time'][prev_idx]):
                                prev_end = npdata['arrival_time'][prev_idx] - flow_start + npdata['fail_time'][prev_idx]
                            elif not np.isnan(npdata['drop_time'][prev_idx]):
                                prev_end = npdata['arrival_time'][prev_idx] - flow_start + npdata['drop_time'][prev_idx]
                            
                            if prev_end is not None and rel_arrival > prev_end:
                                # Draw unfilled timeout box
                                timeout_duration = rel_arrival - prev_end
                                ax.barh(y_offset, timeout_duration, left=prev_end, 
                                       height=bar_height, fill=False, edgecolor='grey', linewidth=1, linestyle='-', alpha=0.6)
                    
                    if not np.isnan(npdata['get_state_time'][idx]):
                        ax.barh(y_offset, npdata['get_state_time'][idx], left=rel_arrival, 
                                height=bar_height, color='yellowgreen', alpha=0.6)
                    elif not np.isnan(npdata['exec_start_time'][idx]):
                        ax.barh(y_offset, npdata['exec_start_time'][idx], left=rel_arrival, 
                                height=bar_height, color='yellowgreen', alpha=0.6)
                    
                    if not np.isnan(npdata['exec_start_time'][idx]) and not np.isnan(npdata['get_state_time'][idx]):
                        duration = npdata['exec_start_time'][idx] - npdata['get_state_time'][idx]
                        start = rel_arrival + npdata['get_state_time'][idx]
                        ax.barh(y_offset, duration, left=start, height=bar_height, color='blueviolet', alpha=0.6)
                    
                    if not np.isnan(npdata['fail_time'][idx]):
                        exec_start_time = 0 if np.isnan(npdata['exec_start_time'][idx]) else npdata['exec_start_time'][idx]
                        duration = max(0.3, npdata['fail_time'][idx] - exec_start_time)
                        start = rel_arrival + exec_start_time
                        ax.barh(y_offset, duration, left=start, height=bar_height, color='red', alpha=0.6)
                    elif not np.isnan(npdata['drop_time'][idx]):
                        exec_start_time = 0 if np.isnan(npdata['exec_start_time'][idx]) else npdata['exec_start_time'][idx]
                        duration = max(0.3, npdata['drop_time'][idx] - exec_start_time)
                        start = rel_arrival + exec_start_time
                        ax.barh(y_offset, duration, left=start, height=bar_height, color='orange', alpha=0.6)
                    elif not np.isnan(npdata['exec_stop_time'][idx]) and not np.isnan(npdata['exec_start_time'][idx]):
                        duration = npdata['exec_stop_time'][idx] - npdata['exec_start_time'][idx]
                        start = rel_arrival + npdata['exec_start_time'][idx]
                        ax.barh(y_offset, duration, left=start, height=bar_height, color='fuchsia', alpha=0.6)
                    
                    if not np.isnan(npdata['set_state_time'][idx]):
                        end_t = np.nanmax([npdata['end_time'][idx], npdata['drop_time'][idx], npdata['fail_time'][idx]])
                        if not np.isnan(end_t):
                            duration = end_t - npdata['set_state_time'][idx]
                            start = rel_arrival + npdata['set_state_time'][idx]
                            ax.barh(y_offset, duration, left=start, height=bar_height, color='violet', alpha=0.6)
            
            from matplotlib.patches import Patch
            legend_elements = [Patch(facecolor=c, alpha=0.6, label=l) for l, c in zip(labels, colors)]
            legend_elements.append(Patch(facecolor='white', edgecolor='grey', linewidth=1, alpha=0.6, label='timeout'))
            ax.legend(handles=legend_elements, loc='upper right')
            
            ax.set_yticks([i * 1.5 for i in range(n_repr)])
            ax.set_yticklabels([f"F{range_flow_ids[i]}_P{range_pkt_ids[i]} ({range_e2e_latencies[i]:.0f})" for i in reversed(repr_idx)])
            ax.set_xlabel('Relative Time (ticks)')
            ax.set_ylabel('Flow')
            ax.set_title('Representative Flow Timelines (Relative to Flow Start)')
            ax.grid(axis='x', alpha=0.3)
            
            plt.tight_layout()
            plt.show()

