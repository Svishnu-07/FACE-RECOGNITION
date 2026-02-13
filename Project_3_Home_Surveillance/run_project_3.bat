@echo off
echo Starting Home Surveillance System...
echo Note: Ensure you are in the 'Project_3_Home_Surveillance' directory or adjust paths.

if not exist "venv" (
    echo Creating virtual environment...
    python -m venv venv
    echo Installing dependencies...
    venv\Scripts\pip install opencv-contrib-python requests numpy
)

echo Running Application...
venv\Scripts\python surveillance_app.py
pause
