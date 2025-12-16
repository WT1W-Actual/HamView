#!/usr/bin/env python3
"""
Test telnet connection to HAM Alert
This simulates what the ESP32 does
"""

import socket
import time
import sys

def test_telnet_connection(username, password):
    """Test telnet connection to HAM Alert"""
    host = "hamalert.org"
    port = 7300
    
    print(f"Connecting to {host}:{port}...")
    
    try:
        # Create socket connection
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(10)
        sock.connect((host, port))
        print("✓ Connected!")
        
        # Read banner
        time.sleep(0.5)
        banner = sock.recv(4096).decode('utf-8', errors='ignore')
        print(f"\nServer Banner:\n{banner}")
        
        # Send username
        print(f"\nSending username: {username}")
        sock.send(f"{username}\r\n".encode())
        time.sleep(0.5)
        
        response = sock.recv(4096).decode('utf-8', errors='ignore')
        print(f"Response: {response}")
        
        # Send password
        print(f"\nSending password: {'*' * len(password)}")
        sock.send(f"{password}\r\n".encode())
        time.sleep(0.5)
        
        response = sock.recv(4096).decode('utf-8', errors='ignore')
        print(f"Response: {response}")
        
        # Try to set JSON mode
        print("\nSending: set/json")
        sock.send("set/json\r\n".encode())
        time.sleep(0.5)
        
        response = sock.recv(4096).decode('utf-8', errors='ignore')
        print(f"Response: {response}")
        
        # Listen for spots
        print("\n" + "="*60)
        print("Listening for spots (will show next 5 messages)...")
        print("="*60)
        
        for i in range(5):
            sock.settimeout(30)  # Wait up to 30 seconds for data
            try:
                data = sock.recv(4096).decode('utf-8', errors='ignore')
                if data:
                    print(f"\n--- Message {i+1} ---")
                    print(data)
                else:
                    print("No data received")
                    break
            except socket.timeout:
                print(f"\nTimeout waiting for message {i+1}")
                break
        
        sock.close()
        print("\n✓ Connection closed successfully")
        return True
        
    except socket.timeout:
        print("✗ Connection timeout")
        return False
    except ConnectionRefusedError:
        print("✗ Connection refused")
        return False
    except Exception as e:
        print(f"✗ Error: {e}")
        return False

def main():
    print("="*60)
    print("HAM Alert Telnet Connection Test")
    print("="*60)
    
    username = input("\nEnter HAM Alert username: ").strip()
    if not username:
        print("Username is required")
        sys.exit(1)
    
    password = input("Enter HAM Alert password: ").strip()
    if not password:
        print("Password is required")
        sys.exit(1)
    
    print()
    success = test_telnet_connection(username, password)
    
    if success:
        print("\n✓ Telnet connection test PASSED")
        print("\nYour ESP32 should be able to connect using these credentials.")
    else:
        print("\n✗ Telnet connection test FAILED")
        print("\nPlease verify:")
        print("  1. Your HAM Alert username and password are correct")
        print("  2. You have an account at https://hamalert.org")
        print("  3. Your account has telnet access enabled")

if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("\n\nTest interrupted by user")
        sys.exit(0)
