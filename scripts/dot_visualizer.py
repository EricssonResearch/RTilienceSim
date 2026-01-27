#!/usr/bin/env python3
"""Convert RTilience DOT files to visually enhanced Graphviz DOT files.

Symbol Legend:
  📥 - Inter-arrival time (source nodes)
  ⏱ - Service/execution time
  ⚙ - Number of replicas/instances
  ⏲ - Offset type/value
  ⚡ - Critical type
  ⏰ - Timeout type
  🔄 - Dynamic type
  💥 - Failures (b=before, d=during, a=after)
  🔧 - Recovery time/probability
  📦D - Distributed state
  📦R - Remote state
  ⚖ - Load balancing type
  💾 - Cache attributes
  Q: - Queue length
  RQ: - Resend queue length
  
  Sparkline: _▁▂▃▄▅▆▇ (for long PMFs with >10 values)

Colors:
  Light blue - Normal nodes
  Light yellow - Nodes with failures
  Light green - Stateful nodes
"""

import re
import sys
from typing import Dict, List, Tuple

def parse_pmf(pmf_str: str) -> str:
    """Convert PMF to compact visual representation."""
    if not pmf_str:
        return ""
    
    # Handle array format [p0,p1,...]
    if pmf_str.startswith('['):
        probs = [float(x) for x in pmf_str.strip('[]').split(',')]
        # Show only non-zero probabilities with their indices
        items = [f"{i}:{p:.2f}" for i, p in enumerate(probs) if p > 0]
        return ','.join(items[:3]) + ('...' if len(items) > 3 else '')
    
    # Handle dict format {t:p,...}
    elif pmf_str.startswith('{'):
        return pmf_str.strip('{}')[:20] + ('...' if len(pmf_str) > 23 else '')
    
    return pmf_str[:15]

def create_pmf_sparkline(pmf_str: str) -> str:
    """Create ASCII sparkline for PMF visualization."""
    if not pmf_str or not pmf_str.startswith('['):
        return ""
    
    probs = [float(x) for x in pmf_str.strip('[]').split(',')]
    if not probs or max(probs) == 0:
        return ""
    
    # Normalize and create bar chart using Unicode block elements U+2581 to U+2587
    max_p = max(probs)
    bars = [int(p / max_p * 7) if p > 0 else 0 for p in probs]
    blocks = ['_', '\u2581', '\u2582', '\u2583', '\u2584', '\u2585', '\u2586', '\u2587']
    return ''.join(blocks[min(b, 7)] for b in bars)

def format_node_label(name: str, attrs: Dict[str, str], is_source: bool = False) -> Tuple[str, bool]:
    """Create compact label for node. Returns (label, use_html)."""
    lines = [f"<B>{name}</B>"]
    
    # Service time (or inter-arrival for source)
    if 'c' in attrs:
        pmf_raw = attrs['c'].strip('"')
        pmf = parse_pmf(pmf_raw)
        symbol = "📥" if is_source else "⏱"
        
        # Add sparkline for long PMFs
        if pmf_raw.startswith('[') and pmf_raw.count(',') > 10:
            sparkline = create_pmf_sparkline(pmf_raw)
            lines.append(f"{symbol} {sparkline}")
        else:
            lines.append(f"{symbol} {pmf}")
    
    # Replicas
    if 'M' in attrs:
        lines.append(f"⚙ ×{attrs['M']}")
    elif 'm' in attrs:
        lines.append(f"⚙ ×{attrs['m']}")
    
    # Offset type for sources only
    if is_source and 'offset_type' in attrs:
        ot = attrs['offset_type'].strip('"')
        lines.append(f"⏲ {ot}")
    
    # Offset attribute for sources
    if is_source and 'offset' in attrs:
        offset_val = attrs['offset'].strip('"')
        lines.append(f"⏲ {offset_val}")
    
    # Type and timeout
    type_info = []
    if 't' in attrs or 'type' in attrs:
        t = attrs.get('t', attrs.get('type', '')).strip('"')
        symbols = {'critical': '⚡', 'timeout': '⏰', 'partial_dl': '⏲', 
                   'cpercent': '%⏰', 'dynamic': '🔄'}
        type_info.append(symbols.get(t, t[:3]))
    
    if 'tout' in attrs:
        type_info.append(f"t={attrs['tout']}")
    elif 'dline' in attrs:
        type_info.append(f"d={attrs['dline']}")
    
    if type_info:
        lines.append(' '.join(type_info))
    
    # Failures
    fails = []
    for k in ['pfail_before', 'pfail_during', 'pfail_after']:
        if k in attrs:
            v = float(attrs[k])
            if v > 0:
                fails.append(f"{k.split('_')[1][0]}:{v:.2f}")
    if fails:
        lines.append(f"💥 {','.join(fails)}")
    
    if 'precover' in attrs:
        lines.append(f"🔧 {attrs['precover']}")
    elif 'pmf_recover' in attrs:
        pmf_raw = attrs['pmf_recover'].strip('"')
        pmf = parse_pmf(pmf_raw)
        if pmf_raw.startswith('[') and pmf_raw.count(',') > 10:
            sparkline = create_pmf_sparkline(pmf_raw)
            lines.append(f"🔧 {sparkline}")
        else:
            lines.append(f"🔧 {pmf}")
    
    # State
    state_parts = []
    if 'state_type' in attrs:
        st = attrs['state_type'].strip('"')
        state_parts.append('📦D' if st == 'distributed' else '📦R')
    
    if 'state_get' in attrs or 'state_set' in attrs:
        g = attrs.get('state_get', '0')
        s = attrs.get('state_set', '0')
        state_parts.append(f"r{g}/w{s}")
    
    if state_parts:
        lines.append(' '.join(state_parts))
    
    # Queue length
    if 'qlen' in attrs:
        lines.append(f"Q:{attrs['qlen']}")
    if 'resend_qlen' in attrs:
        lines.append(f"RQ:{attrs['resend_qlen']}")
    
    # Load balancing
    if 'lb_type' in attrs:
        lb = attrs['lb_type'].strip('"')
        lines.append(f"⚖ {lb}")
    
    # Cache attributes
    cache_info = []
    if 'state_cached' in attrs and attrs['state_cached'] != '0':
        cache_info.append(f"cache={attrs['state_cached']}")
    if 'state_ttl' in attrs:
        cache_info.append(f"ttl={attrs['state_ttl']}")
    if 'state_missratio' in attrs:
        cache_info.append(f"miss={attrs['state_missratio']}%")
    if cache_info:
        lines.append(f"💾 {','.join(cache_info)}")
    
    # Check if we have HTML tags
    use_html = '<B>' in ''.join(lines)
    if use_html:
        label_str = '<BR/>'.join(lines)
    else:
        label_str = '\\n'.join(lines)
    return (label_str, use_html)

def process_dot_file(input_path: str, output_path: str):
    """Convert DOT file with custom attributes to enhanced visual DOT."""
    with open(input_path, 'r') as f:
        content = f.read()
    
    # Normalize multi-line node definitions to single lines
    content = re.sub(r'\[([^\]]+)\]', lambda m: '[' + ' '.join(m.group(1).split()) + ']', content, flags=re.DOTALL)
    
    # First pass: identify source nodes (nodes with no incoming edges)
    edges = re.findall(r'"?(\w+)"?\s*->\s*"?(\w+)"?', content)
    target_nodes = {edge[1] for edge in edges}
    all_nodes = set(re.findall(r'"?(\w+)"?\s*\[', content))
    source_nodes = all_nodes - target_nodes
    
    output_lines = []
    in_graph = False
    
    for line in content.split('\n'):
        stripped = line.strip()
        
        # Graph declaration
        if re.match(r'(di)?graph\s+\w+\s*{', stripped):
            in_graph = True
            output_lines.append(line)
            output_lines.append('  node [shape=box, style="rounded,filled", fillcolor=lightblue, fontname="Arial"];')
            output_lines.append('  edge [fontname="Arial", fontsize=10];')
            continue
        
        # Graph attributes
        if in_graph and 'deadline=' in stripped:
            dl = re.search(r'deadline="?(\d+)"?', stripped)
            if dl:
                output_lines.append(f'  label="⏱ Deadline: {dl.group(1)}";')
                output_lines.append('  labelloc=t;')
            continue
        
        # Node definitions
        node_match = re.match(r'"?(\w+)"?\s*\[(.*)\];?', stripped)
        if node_match and in_graph:
            node_name = node_match.group(1)
            attrs_str = node_match.group(2)
            
            # Parse attributes
            attrs = {}
            for attr_match in re.finditer(r'(\w+)="([^"]*)"', attrs_str):
                attrs[attr_match.group(1)] = attr_match.group(2)
            for attr_match in re.finditer(r'(\w+)=([^,\]]+)', attrs_str):
                if attr_match.group(1) not in attrs:
                    attrs[attr_match.group(1)] = attr_match.group(2).strip()
            
            # Detect if this is a source node (has no incoming edges)
            is_source = node_name in source_nodes
            
            # Create enhanced label
            label, use_html = format_node_label(node_name, attrs, is_source)
            
            # Determine color based on attributes
            color = 'lightblue'
            if any(k in attrs for k in ['pfail_before', 'pfail_during', 'pfail_after']):
                color = 'lightyellow'
            if 'state_type' in attrs:
                color = 'lightgreen'
            
            # Use HTML label format if needed
            if use_html:
                output_lines.append(f'  "{node_name}" [label=<{label}>, fillcolor={color}];')
            else:
                output_lines.append(f'  "{node_name}" [label="{label}", fillcolor={color}];')
            continue
        
        # Pass through edges and other content
        output_lines.append(line)
    
    with open(output_path, 'w') as f:
        f.write('\n'.join(output_lines))
    
    print(f"✓ Converted {input_path} → {output_path}")

if __name__ == '__main__':
    if len(sys.argv) < 2:
        print(__doc__)
        print(f"Usage: {sys.argv[0]} <input.dot> [output.dot]")
        sys.exit(1)
    
    input_file = sys.argv[1]
    output_file = sys.argv[2] if len(sys.argv) > 2 else input_file.replace('.dot', '_visual.dot')
    
    process_dot_file(input_file, output_file)
    print(f"\nRender with: dot -Tpng {output_file} -o output.png")
