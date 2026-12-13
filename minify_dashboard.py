#!/usr/bin/env python3
"""
Script to minify the dashboard HTML in HttpServer.cpp
Run before building to reduce flash usage
"""
import re
import sys
import os

def minify_html(html):
    """Minify HTML for embedded use"""
    # Remove comments (but keep conditional comments for IE)
    html = re.sub(r'<!--(?!\[if).*?-->', '', html, flags=re.DOTALL)
    
    # Remove whitespace around tags
    html = re.sub(r'>\s+<', '><', html)
    
    # Collapse whitespace in text content
    def collapse_text(match):
        content = match.group(1)
        content = re.sub(r'\s+', ' ', content)
        content = content.strip()
        return f'>{content}<'
    
    html = re.sub(r'>([^<]+)<', collapse_text, html)
    
    # Remove redundant attributes
    html = re.sub(r'\s+type="(text/javascript|text/css)"', '', html)
    html = re.sub(r'\s+id=""', '', html)
    html = re.sub(r'\s+class=""', '', html)
    
    # Use short doctype
    html = re.sub(r'<!DOCTYPE[^>]*>', '<!doctype html>', html, flags=re.IGNORECASE)
    
    # Remove empty attributes
    html = re.sub(r'\s+\w+=""', '', html)
    
    # Sort attributes (helps with gzip compression)
    def sort_attrs(match):
        tag = match.group(1)
        attrs = match.group(2)
        attr_list = re.findall(r'(\w+(?:\s*=\s*(?:"[^"]*"|\'[^\']*\'|[^\s>]+))?)', attrs)
        attr_list.sort()
        return f'{tag} {" ".join(attr_list)}'
    
    html = re.sub(r'(<\w+)((?:\s+\w+(?:\s*=\s*(?:"[^"]*"|\'[^\']*\'|[^\s>]+))?)+)', sort_attrs, html)
    
    return html

def extract_and_minify_dashboard(cpp_file):
    """Extract dashboard HTML from HttpServer.cpp, minify it, and write back"""
    with open(cpp_file, 'r', encoding='utf-8') as f:
        content = f.read()
    
    # Find the kIndexHtml PROGMEM string
    # Pattern: static const char kIndexHtml[] PROGMEM = R"html(...)html";
    pattern = r'(static const char kIndexHtml\[\] PROGMEM = R"html\()(.*?)(\)html";)'
    match = re.search(pattern, content, re.DOTALL)
    
    if not match:
        print("ERROR: Could not find kIndexHtml pattern")
        return False
    
    prefix = match.group(1)
    html_content = match.group(2)
    suffix = match.group(3)
    
    print(f"Original HTML size: {len(html_content)} bytes")
    
    # Minify the HTML
    minified = minify_html(html_content)
    
    print(f"Minified HTML size: {len(minified)} bytes")
    print(f"Reduction: {len(html_content) - len(minified)} bytes ({100*(len(html_content)-len(minified))/len(html_content):.1f}%)")
    
    # Reconstruct
    new_content = content[:match.start()] + prefix + minified + suffix + content[match.end():]
    
    # Write back
    with open(cpp_file, 'w', encoding='utf-8') as f:
        f.write(new_content)
    
    print("Dashboard HTML minified successfully!")
    return True

if __name__ == '__main__':
    cpp_file = sys.argv[1] if len(sys.argv) > 1 else 'src/core/web/HttpServer.cpp'
    
    if not os.path.exists(cpp_file):
        print(f"ERROR: File not found: {cpp_file}")
        sys.exit(1)
    
    if extract_and_minify_dashboard(cpp_file):
        sys.exit(0)
    else:
        sys.exit(1)