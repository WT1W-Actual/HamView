#!/usr/bin/env python3
"""
Test script for HAM Alert API connection
This helps verify the API endpoint and response format before deploying to ESP32
"""

import requests
import json
import sys

def test_api_endpoint(url, params=None, auth=None):
    """Test a specific API endpoint"""
    print(f"\n{'='*60}")
    print(f"Testing: {url}")
    if params:
        print(f"Params: {params}")
    if auth:
        print(f"Auth: {auth[0]}:***")
    print('='*60)
    
    try:
        if auth:
            response = requests.get(url, params=params, auth=auth, timeout=10)
        else:
            response = requests.get(url, params=params, timeout=10)
        
        print(f"Status Code: {response.status_code}")
        print(f"Content-Type: {response.headers.get('content-type', 'unknown')}")
        print(f"Response Length: {len(response.text)} bytes")
        print("\nResponse Headers:")
        for key, value in response.headers.items():
            print(f"  {key}: {value}")
        
        print("\nResponse Body:")
        print("-" * 60)
        
        # Try to parse as JSON
        try:
            data = response.json()
            print(json.dumps(data, indent=2))
        except:
            # Not JSON, show raw text
            print(response.text[:1000])  # First 1000 chars
            if len(response.text) > 1000:
                print("\n... (truncated)")
        
        return response
        
    except requests.exceptions.RequestException as e:
        print(f"ERROR: {e}")
        return None

def main():
    print("HAM Alert API Connection Test")
    print("="*60)
    
    # Get credentials if provided
    username = input("Enter HAM Alert username (or press Enter to skip): ").strip()
    password = ""
    if username:
        password = input("Enter HAM Alert password: ").strip()
    
    auth = (username, password) if username else None
    
    # Test various possible endpoints
    endpoints = [
        "https://hamalert.org/api",
        "https://hamalert.org/api/spots",
        "https://hamalert.org/api/spots.php",
        "https://api.hamalert.org/spots",
        "https://www.hamalert.org/api/spots",
        "https://hamalert.org/spots.php",
    ]
    
    print("\nTrying different API endpoints...")
    
    for endpoint in endpoints:
        test_api_endpoint(endpoint, auth=auth)
        input("\nPress Enter to continue to next endpoint (or Ctrl+C to quit)...")
    
    print("\n" + "="*60)
    print("Testing complete!")
    print("\nNote: HAM Alert may require:")
    print("1. Registration at https://hamalert.org")
    print("2. API key or specific authentication method")
    print("3. Different endpoint - check their documentation")
    print("\nVisit https://hamalert.org for more information")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
        sys.exit(0)
