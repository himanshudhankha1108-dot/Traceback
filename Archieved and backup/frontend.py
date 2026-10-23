# File: ~/Documents/C++2/Traceback/frontend.py

import streamlit as st
import requests
import pandas as pd

# FastAPI Backend URL
API_URL = "http://127.0.0.1:8000"

# --- PAGE CONFIGURATION ---
st.set_page_config(page_title="TraceBack | DTU", page_icon="🔍", layout="wide", initial_sidebar_state="expanded")

# --- CUSTOM CSS FOR PREMIUM LOOK ---
st.markdown("""
<style>
    .main-title { font-size: 2.8rem; font-weight: 800; color: #FF4B4B; margin-bottom: 0px; }
    .sub-title { font-size: 1.2rem; color: #A0A0A0; margin-bottom: 30px; }
    .stButton>button { width: 100%; border-radius: 8px; font-weight: bold; }
</style>
""", unsafe_allow_html=True)

# --- SIDEBAR NAVIGATION ---
st.sidebar.title("🔍 TraceBack")
st.sidebar.caption("Smart Campus Recovery System")
st.sidebar.divider()
menu = st.sidebar.radio("Navigation Menu", [
    "📊 Live Dashboard", 
    "📢 Report Lost Item", 
    "✅ Report Found Item", 
    "🤝 Smart Matches & Claims",
    "🛡️ Admin Portal"
])

# --- PAGE: LIVE DASHBOARD ---
if menu == "📊 Live Dashboard":
    st.markdown('<p class="main-title">Campus Lost & Found Directory</p>', unsafe_allow_html=True)
    st.markdown('<p class="sub-title">View all active items across the DTU campus.</p>', unsafe_allow_html=True)
    
    # Top Metrics Row
    col1, col2, col3 = st.columns(3)
    col1.metric(label="Active Lost Items", value="Loading...") # Will be dynamic later
    col2.metric(label="Active Found Items", value="Loading...")
    col3.metric(label="Successful Recoveries", value="Loading...")
    st.divider()

    if st.button("🔄 Refresh Database"):
        with st.spinner("Fetching secure data from C++ Engine..."):
            res = requests.get(f"{API_URL}/items")
            if res.status_code == 200:
                items = res.json().get("data", [])
                if items:
                    # Convert JSON to a Pandas DataFrame for a beautiful interactive table
                    df = pd.DataFrame(items)
                    st.dataframe(df, use_container_width=True, hide_index=True)
                else:
                    st.info("No items in the database yet.")
            else:
                st.error("Backend is offline.")

# --- PAGE: REPORT LOST ITEM ---
elif menu == "📢 Report Lost Item":
    st.markdown('<p class="main-title">Report a Lost Item</p>', unsafe_allow_html=True)
    st.markdown('<p class="sub-title">Our C++ matching engine will instantly scan for found items.</p>', unsafe_allow_html=True)
    
    with st.form("lost_item_form"):
        col1, col2 = st.columns(2)
        with col1:
            name = st.text_input("Item Name (e.g., MacBook Air)")
            category = st.selectbox("Category", ["Electronics", "ID & Wallets", "Books", "Accessories", "Other"])
            color = st.text_input("Color")
            date_lost = st.date_input("When was it lost?")
        with col2:
            location = st.text_input("Lost Location (e.g., VVS Hostel, Library)")
            reporter_id = st.text_input("Your Roll Number (e.g., 2K24/CSE/102)")
            desc = st.text_area("Additional Description / Marks")
            
        st.divider()
        st.write("📷 Attach Proof (Optional)")
        image = st.file_uploader("Upload Image", type=["jpg", "png", "jpeg"])
        
        submitted = st.form_submit_button("🚀 Submit Lost Report")
        
        if submitted:
            # We will send this to FastAPI just like before
            payload = {
                "name": name, "category": category, "color": color, 
                "location": location, "description": desc, "reporterId": reporter_id
            }
            res = requests.post(f"{API_URL}/report-lost", json=payload)
            if res.status_code == 200:
                st.success(f"Report Submitted! Item ID: {res.json().get('id', 'Unknown')}")
            else:
                st.error("Submission failed.")

# --- PAGE: REPORT FOUND ITEM ---
elif menu == "✅ Report Found Item":
    st.markdown('<p class="main-title">Report a Found Item</p>', unsafe_allow_html=True)
    st.markdown('<p class="sub-title">Help a fellow student get their belongings back.</p>', unsafe_allow_html=True)
    st.warning("⚠️ Note: Found item API route needs to be added to FastAPI next!")
    
    with st.form("found_item_form"):
        col1, col2 = st.columns(2)
        with col1:
            name = st.text_input("Item Name")
            category = st.selectbox("Category", ["Electronics", "ID & Wallets", "Books", "Accessories", "Other"])
        with col2:
            location = st.text_input("Where did you find it?")
            storage = st.text_input("Where is it stored now? (e.g., Guard Room A)")
        
        image = st.file_uploader("Upload Item Photo", type=["jpg", "png"])
        submitted = st.form_submit_button("Submitting Found Item (Coming Soon)")

# --- OTHER PAGES ---
elif menu == "🤝 Smart Matches & Claims":
    st.markdown('<p class="main-title">Matches & Claims</p>', unsafe_allow_html=True)
    st.info("The AI-powered matching system will be integrated here.")

elif menu == "🛡️ Admin Portal":
    st.markdown('<p class="main-title">Admin Handover Desk</p>', unsafe_allow_html=True)
    st.info("Admin portal for verifying OTPs and returning items to students.")