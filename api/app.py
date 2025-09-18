#!/usr/bin/env python3
"""
Flask API wrapper for Blockchain-Based Process Auditing System
Provides REST endpoints to interact with the C backend
"""

import os
import sys
import json
import subprocess
import sqlite3
import threading
import time
from datetime import datetime
from flask import Flask, request, jsonify, render_template_string
from flask_cors import CORS

app = Flask(__name__)
CORS(app)  # Enable CORS for frontend integration

# Base paths (absolute) relative to this file
BASE_DIR = os.path.abspath(os.path.dirname(__file__))
ROOT_DIR = os.path.abspath(os.path.join(BASE_DIR, os.pardir))
WEB_DIR = os.path.join(ROOT_DIR, 'web')
BACKEND_DIR = os.path.join(ROOT_DIR, 'backend')

# Configuration - absolute paths
BACKEND_EXECUTABLE = os.path.join(BACKEND_DIR, 'blockchain.exe' if os.name == 'nt' else 'blockchain')
DATABASE_FILE = os.path.join(ROOT_DIR, 'db.sqlite3')
LOG_FILE = os.path.join(BACKEND_DIR, 'blockchain_log.txt')

# Global variables for blockchain state
blockchain_data = {}
audit_running = False
audit_thread = None

def init_database():
    """Initialize SQLite database for storing blockchain logs"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        # Create blocks table
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS blocks (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                index_num INTEGER NOT NULL,
                data TEXT NOT NULL,
                timestamp INTEGER NOT NULL,
                prev_hash TEXT NOT NULL,
                hash TEXT NOT NULL,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        ''')
        
        # Create audit_sessions table
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS audit_sessions (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                session_id TEXT UNIQUE NOT NULL,
                start_time DATETIME NOT NULL,
                end_time DATETIME,
                status TEXT DEFAULT 'running',
                blocks_count INTEGER DEFAULT 0,
                created_at DATETIME DEFAULT CURRENT_TIMESTAMP
            )
        ''')
        
        conn.commit()
        conn.close()
        print(f"Database initialized: {DATABASE_FILE}")
        
    except Exception as e:
        print(f"Error initializing database: {e}")

def run_backend_audit(capture_count=10, interval=5, session_id=None):
    """Run the C backend for process auditing"""
    global blockchain_data, audit_running
    
    try:
        # Check if backend executable exists
        if not os.path.exists(BACKEND_EXECUTABLE):
            return {"error": "Backend executable not found. Please compile the C backend first."}
        
        # Run backend with JSON output
        cmd = [BACKEND_EXECUTABLE, "-j", "-c", str(capture_count), "-i", str(interval)]
        
        print(f"Running backend command: {' '.join(cmd)}")
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
        
        if result.returncode == 0:
            # Parse JSON output
            try:
                blockchain_data = json.loads(result.stdout)
                save_to_database(blockchain_data, session_id)
                return {"success": True, "data": blockchain_data}
            except json.JSONDecodeError as e:
                return {"error": f"Failed to parse JSON output: {e}"}
        else:
            return {"error": f"Backend execution failed: {result.stderr}"}
            
    except subprocess.TimeoutExpired:
        return {"error": "Backend execution timed out"}
    except Exception as e:
        return {"error": f"Backend execution error: {e}"}

def save_to_database(blockchain_data, session_id=None):
    """Save blockchain data to SQLite database"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        if session_id:
            # Update audit session
            cursor.execute('''
                UPDATE audit_sessions 
                SET end_time = CURRENT_TIMESTAMP, status = 'completed', blocks_count = ?
                WHERE session_id = ?
            ''', (len(blockchain_data.get('blockchain', [])), session_id))
        
        # Save blocks
        for block in blockchain_data.get('blockchain', []):
            cursor.execute('''
                INSERT OR REPLACE INTO blocks 
                (index_num, data, timestamp, prev_hash, hash)
                VALUES (?, ?, ?, ?, ?)
            ''', (
                block['index'],
                block['data'],
                block['timestamp'],
                block['prev_hash'],
                block['hash']
            ))
        
        conn.commit()
        conn.close()
        
    except Exception as e:
        print(f"Error saving to database: {e}")

def get_database_stats():
    """Get statistics from the database"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        # Get total blocks count
        cursor.execute("SELECT COUNT(*) FROM blocks")
        total_blocks = cursor.fetchone()[0]
        
        # Get latest audit session
        cursor.execute("""
            SELECT session_id, start_time, end_time, status, blocks_count 
            FROM audit_sessions 
            ORDER BY created_at DESC 
            LIMIT 1
        """)
        latest_session = cursor.fetchone()
        
        conn.close()
        
        return {
            "total_blocks": total_blocks,
            "latest_session": {
                "session_id": latest_session[0] if latest_session else None,
                "start_time": latest_session[1] if latest_session else None,
                "end_time": latest_session[2] if latest_session else None,
                "status": latest_session[3] if latest_session else None,
                "blocks_count": latest_session[4] if latest_session else 0
            }
        }
        
    except Exception as e:
        return {"error": f"Database error: {e}"}

@app.route('/')
def index():
    """Serve the main dashboard"""
    index_path = os.path.join(WEB_DIR, 'index.html')
    with open(index_path, 'r', encoding='utf-8') as f:
        return render_template_string(f.read())

@app.route('/api/status', methods=['GET'])
def get_status():
    """Get system status and statistics"""
    stats = get_database_stats()
    return jsonify({
        "status": "running",
        "audit_running": audit_running,
        "backend_executable_exists": os.path.exists(BACKEND_EXECUTABLE),
        "database_file_exists": os.path.exists(DATABASE_FILE),
        "statistics": stats
    })

@app.route('/api/audit/run', methods=['POST'])
def run_audit():
    """Start a new process audit session"""
    global audit_running, audit_thread
    
    if audit_running:
        return jsonify({"error": "Audit already running"}), 400
    
    try:
        data = request.get_json() or {}
        capture_count = data.get('capture_count', 10)
        interval = data.get('interval', 5)
        session_id = f"audit_{int(time.time())}"
        
        # Validate parameters
        if not (1 <= capture_count <= 100):
            return jsonify({"error": "capture_count must be between 1 and 100"}), 400
        if not (1 <= interval <= 60):
            return jsonify({"error": "interval must be between 1 and 60 seconds"}), 400
        
        # Start audit in background thread
        audit_running = True
        audit_thread = threading.Thread(
            target=lambda: run_backend_audit(capture_count, interval, session_id)
        )
        audit_thread.start()
        
        # Create audit session record
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        cursor.execute('''
            INSERT INTO audit_sessions (session_id, start_time, status)
            VALUES (?, CURRENT_TIMESTAMP, 'running')
        ''', (session_id,))
        conn.commit()
        conn.close()
        
        return jsonify({
            "success": True,
            "session_id": session_id,
            "message": f"Audit started with {capture_count} captures every {interval} seconds"
        })
        
    except Exception as e:
        audit_running = False
        return jsonify({"error": str(e)}), 500

@app.route('/api/audit/stop', methods=['POST'])
def stop_audit():
    """Stop the current audit session"""
    global audit_running
    
    if not audit_running:
        return jsonify({"error": "No audit running"}), 400
    
    audit_running = False
    return jsonify({"success": True, "message": "Audit stopped"})

@app.route('/api/blockchain', methods=['GET'])
def get_blockchain():
    """Get the current blockchain data"""
    if not blockchain_data:
        return jsonify({"error": "No blockchain data available"}), 404
    
    return jsonify(blockchain_data)

@app.route('/api/blockchain/latest', methods=['GET'])
def get_latest_block():
    """Get the latest block from the blockchain"""
    if not blockchain_data or not blockchain_data.get('blockchain'):
        return jsonify({"error": "No blockchain data available"}), 404
    
    latest_block = blockchain_data['blockchain'][-1]
    return jsonify(latest_block)

@app.route('/api/blockchain/verify', methods=['POST'])
def verify_blockchain():
    """Verify blockchain integrity"""
    try:
        if not os.path.exists(BACKEND_EXECUTABLE):
            return jsonify({"error": "Backend executable not found"}), 500
        
        # Run backend with verification flag
        cmd = [BACKEND_EXECUTABLE, "-v", "-j", "-c", "1"]
        result = subprocess.run(cmd, capture_output=True, text=True, timeout=60)
        
        if result.returncode == 0:
            return jsonify({"success": True, "verified": True, "message": "Blockchain integrity verified"})
        else:
            return jsonify({"success": False, "verified": False, "error": result.stderr})
            
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/api/database/blocks', methods=['GET'])
def get_database_blocks():
    """Get all blocks from the database"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        cursor.execute('''
            SELECT index_num, data, timestamp, prev_hash, hash, created_at
            FROM blocks 
            ORDER BY index_num
        ''')
        
        blocks = []
        for row in cursor.fetchall():
            blocks.append({
                "index": row[0],
                "data": row[1],
                "timestamp": row[2],
                "prev_hash": row[3],
                "hash": row[4],
                "created_at": row[5]
            })
        
        conn.close()
        return jsonify({"blocks": blocks, "count": len(blocks)})
        
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.route('/api/database/sessions', methods=['GET'])
def get_audit_sessions():
    """Get all audit sessions from the database"""
    try:
        conn = sqlite3.connect(DATABASE_FILE)
        cursor = conn.cursor()
        
        cursor.execute('''
            SELECT session_id, start_time, end_time, status, blocks_count, created_at
            FROM audit_sessions 
            ORDER BY created_at DESC
        ''')
        
        sessions = []
        for row in cursor.fetchall():
            sessions.append({
                "session_id": row[0],
                "start_time": row[1],
                "end_time": row[2],
                "status": row[3],
                "blocks_count": row[4],
                "created_at": row[5]
            })
        
        conn.close()
        return jsonify({"sessions": sessions, "count": len(sessions)})
        
    except Exception as e:
        return jsonify({"error": str(e)}), 500

@app.errorhandler(404)
def not_found(error):
    return jsonify({"error": "Endpoint not found"}), 404

@app.errorhandler(500)
def internal_error(error):
    return jsonify({"error": "Internal server error"}), 500

if __name__ == '__main__':
    # Initialize database
    init_database()
    
    # Check if backend executable exists
    if not os.path.exists(BACKEND_EXECUTABLE):
        print(f"Warning: Backend executable not found at {BACKEND_EXECUTABLE}")
        print("Please compile the C backend first using: make -C ../backend")
    
    print("Starting Flask API server...")
    print("Available endpoints:")
    print("  GET  /api/status - System status")
    print("  POST /api/audit/run - Start audit")
    print("  POST /api/audit/stop - Stop audit")
    print("  GET  /api/blockchain - Get blockchain data")
    print("  GET  /api/blockchain/latest - Get latest block")
    print("  POST /api/blockchain/verify - Verify blockchain")
    print("  GET  /api/database/blocks - Get all blocks from DB")
    print("  GET  /api/database/sessions - Get audit sessions")
    
    app.run(host='0.0.0.0', port=5000, debug=True)
