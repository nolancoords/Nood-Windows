"""Nood auth server: passwordless email-code sign-in.

Run locally:
    pip install -r requirements.txt
    uvicorn server:app --reload --port 8000

With no SMTP_HOST set, codes are printed to this console instead of emailed.
"""
import hashlib
import hmac
import os
import re
import secrets
import smtplib
import sqlite3
import time
from contextlib import contextmanager
from email.message import EmailMessage
from typing import Optional

from fastapi import FastAPI, Header, HTTPException, Request
from fastapi.exceptions import RequestValidationError
from fastapi.responses import JSONResponse
from pydantic import BaseModel

DB_PATH = os.environ.get("NOOD_DB", "nood.db")
SECRET = os.environ.get("NOOD_SECRET", "dev-secret-change-me")
CODE_TTL = 10 * 60        # seconds a code stays valid
RESEND_COOLDOWN = 30      # seconds between code requests per email
MAX_ATTEMPTS = 5          # wrong guesses before the code is burned

EMAIL_RE = re.compile(r"^[^@\s]+@[^@\s]+\.[^@\s]+$")

app = FastAPI(title="Nood auth")


# ---------- database ----------

@contextmanager
def db():
    con = sqlite3.connect(DB_PATH)
    con.row_factory = sqlite3.Row
    try:
        yield con
        con.commit()
    finally:
        con.close()


def init_db():
    with db() as con:
        con.executescript(
            """
            CREATE TABLE IF NOT EXISTS users (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                email TEXT UNIQUE NOT NULL,
                phone TEXT,
                created_at INTEGER NOT NULL
            );
            CREATE TABLE IF NOT EXISTS codes (
                email TEXT PRIMARY KEY,
                code_hash TEXT NOT NULL,
                phone TEXT,
                expires_at INTEGER NOT NULL,
                attempts INTEGER NOT NULL DEFAULT 0,
                sent_at INTEGER NOT NULL
            );
            CREATE TABLE IF NOT EXISTS sessions (
                token_hash TEXT PRIMARY KEY,
                user_id INTEGER NOT NULL REFERENCES users(id),
                created_at INTEGER NOT NULL
            );
            """
        )


init_db()


# ---------- helpers ----------

def hash_code(email: str, code: str) -> str:
    return hashlib.sha256(f"{email}:{code}:{SECRET}".encode()).hexdigest()


def hash_token(token: str) -> str:
    return hashlib.sha256(token.encode()).hexdigest()


def clean_email(value: str) -> str:
    email = value.strip().lower()
    if not EMAIL_RE.match(email) or len(email) > 254:
        raise HTTPException(400, "Enter a valid email address.")
    return email


def clean_phone(value: Optional[str]) -> Optional[str]:
    if not value or not value.strip():
        return None
    phone = re.sub(r"[^\d+]", "", value)
    digits = phone.replace("+", "")
    if not 7 <= len(digits) <= 15:
        raise HTTPException(400, "Enter a valid phone number or leave it blank.")
    return phone


def deliver(email: str, code: str):
    host = os.environ.get("SMTP_HOST")
    if not host:
        print(f"\n=== Nood sign-in code for {email}: {code} ===\n", flush=True)
        return
    msg = EmailMessage()
    msg["Subject"] = "Your Nood sign-in code"
    msg["From"] = os.environ.get("SMTP_FROM", os.environ.get("SMTP_USER", "nood@localhost"))
    msg["To"] = email
    msg.set_content(f"Your Nood code is {code}. It expires in {CODE_TTL // 60} minutes.")
    with smtplib.SMTP(host, int(os.environ.get("SMTP_PORT", "587"))) as smtp:
        smtp.starttls()
        if os.environ.get("SMTP_USER"):
            smtp.login(os.environ["SMTP_USER"], os.environ.get("SMTP_PASS", ""))
        smtp.send_message(msg)


def bearer(authorization: Optional[str]) -> str:
    if not authorization or not authorization.lower().startswith("bearer "):
        raise HTTPException(401, "Not signed in.")
    return authorization[7:].strip()


# ---------- error shape: {"error": "..."} ----------

@app.exception_handler(HTTPException)
async def http_error(_: Request, exc: HTTPException):
    return JSONResponse({"error": exc.detail}, status_code=exc.status_code)


@app.exception_handler(RequestValidationError)
async def validation_error(_: Request, __: RequestValidationError):
    return JSONResponse({"error": "Invalid request."}, status_code=400)


# ---------- endpoints ----------

class CodeRequest(BaseModel):
    email: str
    phone: Optional[str] = None


class VerifyRequest(BaseModel):
    email: str
    code: str


@app.post("/auth/request-code")
def request_code(body: CodeRequest):
    email = clean_email(body.email)
    phone = clean_phone(body.phone)
    now = int(time.time())
    with db() as con:
        row = con.execute("SELECT * FROM codes WHERE email = ?", (email,)).fetchone()
        if row and now - row["sent_at"] < RESEND_COOLDOWN:
            wait = RESEND_COOLDOWN - (now - row["sent_at"])
            raise HTTPException(429, f"Please wait {wait}s before requesting another code.")
        if phone is None and row:
            phone = row["phone"]  # a resend keeps the phone from the first request
        code = f"{secrets.randbelow(10**6):06d}"
        con.execute(
            "INSERT OR REPLACE INTO codes (email, code_hash, phone, expires_at, attempts, sent_at) "
            "VALUES (?, ?, ?, ?, 0, ?)",
            (email, hash_code(email, code), phone, now + CODE_TTL, now),
        )
    deliver(email, code)
    return {"ok": True}


@app.post("/auth/verify")
def verify(body: VerifyRequest):
    email = clean_email(body.email)
    code = body.code.strip()
    now = int(time.time())
    with db() as con:
        row = con.execute("SELECT * FROM codes WHERE email = ?", (email,)).fetchone()
        if not row:
            raise HTTPException(400, "No code was requested for this email.")
        if row["expires_at"] < now:
            con.execute("DELETE FROM codes WHERE email = ?", (email,))
            con.commit()
            raise HTTPException(400, "That code has expired. Request a new one.")
        if row["attempts"] >= MAX_ATTEMPTS:
            con.execute("DELETE FROM codes WHERE email = ?", (email,))
            con.commit()
            raise HTTPException(429, "Too many attempts. Request a new code.")
        if not hmac.compare_digest(row["code_hash"], hash_code(email, code)):
            con.execute("UPDATE codes SET attempts = attempts + 1 WHERE email = ?", (email,))
            con.commit()
            raise HTTPException(400, "Incorrect code.")

        con.execute("DELETE FROM codes WHERE email = ?", (email,))
        user = con.execute("SELECT * FROM users WHERE email = ?", (email,)).fetchone()
        if user is None:
            cur = con.execute(
                "INSERT INTO users (email, phone, created_at) VALUES (?, ?, ?)",
                (email, row["phone"], now),
            )
            user_id = cur.lastrowid
        else:
            user_id = user["id"]
            if row["phone"] and not user["phone"]:
                con.execute("UPDATE users SET phone = ? WHERE id = ?", (row["phone"], user_id))

        token = secrets.token_urlsafe(32)
        con.execute(
            "INSERT INTO sessions (token_hash, user_id, created_at) VALUES (?, ?, ?)",
            (hash_token(token), user_id, now),
        )
    return {"token": token, "email": email}


@app.get("/auth/me")
def me(authorization: Optional[str] = Header(default=None)):
    token = bearer(authorization)
    with db() as con:
        user = con.execute(
            "SELECT u.email, u.phone FROM sessions s JOIN users u ON u.id = s.user_id "
            "WHERE s.token_hash = ?",
            (hash_token(token),),
        ).fetchone()
    if not user:
        raise HTTPException(401, "Session expired. Please sign in again.")
    return {"email": user["email"], "phone": user["phone"]}


@app.post("/auth/logout")
def logout(authorization: Optional[str] = Header(default=None)):
    token = bearer(authorization)
    with db() as con:
        con.execute("DELETE FROM sessions WHERE token_hash = ?", (hash_token(token),))
    return {"ok": True}
