# File: ~/Documents/C++2/Traceback/app.py

import subprocess
import json
import os
import shutil
from fastapi import FastAPI, HTTPException, UploadFile, File, Form, Request, Header
from fastapi.middleware.cors import CORSMiddleware
from fastapi.staticfiles import StaticFiles
from pydantic import BaseModel
from typing import Optional

app = FastAPI(title="TraceBack Smart Campus API")

GUARD_SECRET_TOKEN = "TB-SEC-SESSION-7788"

# Enable CORS
app.add_middleware(
    CORSMiddleware,
    allow_origins=["*"],
    allow_credentials=True,
    allow_methods=["*"],
    allow_headers=["*"],
)

UPLOAD_DIR = "uploads"
os.makedirs(UPLOAD_DIR, exist_ok=True)
app.mount("/uploads", StaticFiles(directory=UPLOAD_DIR), name="uploads")

def run_cpp_engine(action: str, payload: dict):
    try:
        result = subprocess.run(
            ["./traceback_api", "--action", action, "--payload", json.dumps(payload)],
            capture_output=True,
            text=True,
            check=True
        )
        # Extract the JSON line from C++ output (skipping any [LOAD] console logs)
        lines = result.stdout.strip().splitlines()
        json_line = ""
        for line in reversed(lines):
            line_str = line.strip()
            if line_str.startswith("{") and line_str.endswith("}"):
                json_line = line_str
                break
        if not json_line:
            raise HTTPException(status_code=500, detail=f"No JSON found in C++ output: {result.stdout}")

        cpp_response = json.loads(json_line)
        if cpp_response.get("status") == "error":
            raise HTTPException(status_code=400, detail=cpp_response.get("message"))
        return cpp_response

    except subprocess.CalledProcessError as e:
        raise HTTPException(status_code=500, detail=f"C++ Engine Error: {e.stderr}")
    except json.JSONDecodeError:
        raise HTTPException(status_code=500, detail="Failed to parse C++ output as JSON")

# --- API ENDPOINTS (Matched to static/index.html) ---

@app.post("/api/report-lost")
async def report_lost(
    name: str = Form(...),
    category: str = Form("Other"),
    color: str = Form("N/A"),
    location: str = Form("Campus"),
    reporterId: str = Form("anonymous"),
    description: str = Form(""),
    extraDateOrStorage: str = Form("2026-10-18"),
    image: Optional[UploadFile] = File(None)
):
    img_path = ""
    if image and image.filename:
        filename = f"{os.urandom(4).hex()}_{image.filename}"
        filepath = os.path.join(UPLOAD_DIR, filename)
        with open(filepath, "wb") as buffer:
            shutil.copyfileobj(image.file, buffer)
        img_path = f"/uploads/{filename}"

    payload = {
        "name": name, "category": category, "color": color,
        "location": location, "reporterId": reporterId,
        "description": description, "lastSeenDate": extraDateOrStorage,
        "reportDate": "2026-10-18", "imagePath": img_path
    }
    return run_cpp_engine("report_lost", payload)

@app.post("/api/report-found")
async def report_found(
    name: str = Form(...),
    category: str = Form("Other"),
    color: str = Form("N/A"),
    location: str = Form("Campus"),
    extraDateOrStorage: str = Form("Main Reception Desk"),
    reporterId: str = Form("anonymous"),
    description: str = Form(""),
    image: Optional[UploadFile] = File(None)
):
    img_path = ""
    if image and image.filename:
        filename = f"{os.urandom(4).hex()}_{image.filename}"
        filepath = os.path.join(UPLOAD_DIR, filename)
        with open(filepath, "wb") as buffer:
            shutil.copyfileobj(image.file, buffer)
        img_path = f"/uploads/{filename}"

    payload = {
        "name": name, "category": category, "color": color,
        "location": location, "storageLocation": extraDateOrStorage,
        "reporterId": reporterId, "description": description,
        "reportDate": "2026-10-18", "imagePath": img_path
    }
    return run_cpp_engine("report_found", payload)

@app.get("/api/matches/{item_id}")
def get_matches(item_id: str):
    return run_cpp_engine("get_matches", {"itemId": item_id})

@app.post("/api/claim")
async def submit_claim(
    itemId: str = Form(...),
    claimantName: str = Form(...),
    claimantId: str = Form("anonymous"),
    contact: str = Form(...),
    proof: str = Form(...),
    proofImage: Optional[UploadFile] = File(None)
):
    img_path = ""
    if proofImage and proofImage.filename:
        filename = f"{os.urandom(4).hex()}_{proofImage.filename}"
        filepath = os.path.join(UPLOAD_DIR, filename)
        with open(filepath, "wb") as buffer:
            shutil.copyfileobj(proofImage.file, buffer)
        img_path = f"/uploads/{filename}"

    payload = {
        "itemId": itemId, 
        "name": claimantName,
        "contact": contact, 
        "proof": proof,
        "claimantId": claimantId, 
        "proofImagePath": img_path,
        "claimDate": "2026-10-18"
    }
    return run_cpp_engine("submit_claim", payload)

@app.get("/api/claims/track/{claim_id}")
def track_claim(claim_id: str):
    return run_cpp_engine("track_claim", {"claimId": claim_id})

@app.get("/api/claims")
def get_all_claims():
    return run_cpp_engine("get_claims", {})

@app.get("/api/items")
def get_all_items():
    return run_cpp_engine("get_items", {})

class GuardLoginModel(BaseModel):
    badgeId: str
    pin: str

@app.post("/api/guard/login")
def guard_login(req: GuardLoginModel):
    badge = req.badgeId.strip().upper()
    pin = req.pin.strip()
    if (badge in ["DTU-SEC-101", "GUARD", "ADMIN"]) and (pin in ["7788", "2026"]):
        return {
            "status": "success",
            "token": GUARD_SECRET_TOKEN,
            "badgeId": "DTU-SEC-101",
            "officer": "Head Security Officer",
            "station": "Central Library Custody Locker"
        }
    return {
        "status": "error",
        "message": "Invalid Security Badge ID or PIN. Access Denied."
    }

class VerifyClaimModel(BaseModel):
    claimId: str

@app.post("/api/admin/verify-claim")
def verify_claim(req: VerifyClaimModel, x_guard_token: Optional[str] = Header(None)):
    if x_guard_token != GUARD_SECRET_TOKEN:
        raise HTTPException(status_code=401, detail="Unauthorized: Guard Desk Authentication Required")
    return run_cpp_engine("verify_claim", {"claimId": req.claimId})

class RejectClaimModel(BaseModel):
    claimId: str

@app.post("/api/admin/reject-claim")
def reject_claim(req: RejectClaimModel, x_guard_token: Optional[str] = Header(None)):
    if x_guard_token != GUARD_SECRET_TOKEN:
        raise HTTPException(status_code=401, detail="Unauthorized: Guard Desk Authentication Required")
    return run_cpp_engine("reject_claim", {"claimId": req.claimId})

class HandoverModel(BaseModel):
    otp: str

@app.post("/api/admin/handover")
def handover_item(req: HandoverModel, x_guard_token: Optional[str] = Header(None)):
    if x_guard_token != GUARD_SECRET_TOKEN:
        raise HTTPException(status_code=401, detail="Unauthorized: Guard Desk Authentication Required")
    return run_cpp_engine("handover_otp", {"otp": req.otp})

class ResolveItemModel(BaseModel):
    itemId: str

@app.post("/api/items/resolve")
def resolve_item(req: ResolveItemModel):
    return run_cpp_engine("resolve_item", {"itemId": req.itemId})

# Serve the static frontend (Your index.html!)
app.mount("/", StaticFiles(directory="static", html=True), name="static")