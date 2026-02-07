from docx import Document
from docx.shared import Pt, Inches, RGBColor
from docx.enum.text import WD_ALIGN_PARAGRAPH

def add_heading(doc, text, level):
    h = doc.add_heading(text, level=level)
    run = h.runs[0]
    run.font.color.rgb = RGBColor(0, 51, 102) # Dark Blue
    run.font.name = 'Arial'

def add_paragraph(doc, text, bold=False, italic=False, align=WD_ALIGN_PARAGRAPH.JUSTIFY):
    p = doc.add_paragraph(text)
    p.alignment = align
    if bold:
        p.runs[0].font.bold = True
    if italic:
        p.runs[0].font.italic = True
    p.runs[0].font.name = 'Times New Roman'
    p.runs[0].font.size = Pt(11)

def add_bullet(doc, text):
    p = doc.add_paragraph(text, style='List Bullet')
    p.runs[0].font.name = 'Times New Roman'
    p.runs[0].font.size = Pt(11)

document = Document()

# TITLE
title = document.add_heading('Smart Waste Management System\n(SmartBin)', 0)
title.alignment = WD_ALIGN_PARAGRAPH.CENTER
run = title.runs[0]
run.font.color.rgb = RGBColor(0, 0, 0)
run.font.name = 'Arial'
run.font.bold = True

document.add_paragraph('\n')

# 1. INTRODUCTION
add_heading(document, '1. Project Overview', 1)
add_paragraph(document, "The Smart Waste Management System constitutes an advanced automated solution designed to segregating waste into four distinct categories: Plastic, Paper, Metal, and Food (Wet Waste). Utilizing a robust combination of industrial-grade sensors, microcontrollers, Artificial Intelligence (Computer Vision), and IoT (Internet of Things) technology, this system effectively identifies, sorts, and tracks waste levels in real-time without human intervention. This project addresses the critical global challenge of inefficient recycling and landfill overflow.")

# 2. ARCHITECTURE
add_heading(document, '2. System Architecture & Technology Stack', 1)
add_paragraph(document, "The system architecture is bifurcated into two primary processing units that communicate via UART protocol, supplemented by a cloud-based interface for remote monitoring.")

add_heading(document, 'A. Hardware Components', 2)
add_bullet(document, "Control Unit (Arduino Uno): Acts as the central processing brain, managing sensor data acquisition, motor actuation, and logical decision-making.")
add_bullet(document, "AI & IoT Unit (ESP32-CAM): Serves as the vision and connectivity hub. It captures high-resolution images for local AI classification and transmits telemetry data to the cloud.")
add_bullet(document, "Sensors: Includes Infrared (IR) for object detection, Inductive Proximity for metal detection, and Moisture Sensors for wet waste identification.")
add_bullet(document, "Actuators: Features a Stepper Motor (28BYJ-48) for precise bin rotation and a Servo Motor (SG90) for the flap release mechanism.")

add_heading(document, 'B. Software & Technologies', 2)
add_bullet(document, "Embedded C++: Utilized for firmware development on both microcontroller architectures.")
add_bullet(document, "Edge Impulse (Machine Learning): A custom-trained MobileNetV2 image classification model deployed on the ESP32 edge device, capable of distinguishing Plastic from Paper.")
add_bullet(document, "Blynk IoT Platform: Provides a real-time mobile dashboard for monitoring fill levels and receiving 'Bin Full' push notifications.")

# 3. WORKFLOW
add_heading(document, '3. Operational Workflow', 1)
add_paragraph(document, "The system operates through a deterministic state machine following this sequence:")

add_heading(document, 'Step 1: Initialization', 3)
add_paragraph(document, "The system remains in a low-power idle state until the IR Sensor detects an object placed in the intake chamber.")

add_heading(document, 'Step 2: Sensor Fusion Analysis (Fast Path)', 3)
add_paragraph(document, "To optimize energy consumption, the system performs rapid reading of analog sensors:")
add_bullet(document, "Moisture Analysis: If conductivity is detected (Wet Waste), the object is immediately classified as 'Food'.")
add_bullet(document, "Inductive Scan: If the inductive field is disrupted, the object is classified as 'Metal'.")

add_heading(document, 'Step 3: AI Computer Vision (Smart Path)', 3)
add_paragraph(document, "If immediate sensors serve negative results (indicating dry, non-metal waste), the Arduino triggers the ESP32-CAM. The camera captures an image, and the on-board Neural Network infers the object type (Plastic vs. Paper) with a confidence score.")

add_heading(document, 'Step 4: Actuation & Sorting', 3)
add_paragraph(document, "Upon classification, the Stepper Motor rotates the internal multi-compartment container to the specific calibrated angle. The Servo Motor then activates the trapdoor, depositing the waste into the separated bin.")

# 4. TECH SPECS
add_heading(document, '4. Technical Specifications', 1)
add_bullet(document, "AI Model: Quantized MobileNetV2 (96x96 or 240x240 input), Inference Time ~300ms.")
add_bullet(document, "IoT Protocol: Wi-Fi (802.11 b/g/n) communicating via Virtual Pins to Blynk Cloud.")
add_bullet(document, "Sorting Logic: Calibrated Stepper Positions (0, 339, 876, 1357 steps) corresponding to 4 quadrants.")

# 5. EXHIBITION GUIDE
add_heading(document, 'Appendix: Exhibition Presentation Guidelines', 1)
add_paragraph(document, "The following Q&A guide is designed to assist presenters in explaining the project to judges and visitors.")

add_heading(document, 'Q: What differentiates this from a normal bin?', 3)
add_paragraph(document, "A: \"It transforms a passive container into an active sorting agent. By integrating AI and IoT, it eliminates human error in recycling and provides real-time data analytics to waste management authorities.\"")

add_heading(document, 'Q: How accurate is the sorting?', 3)
add_paragraph(document, "A: \"The system uses a 'Multi-Sensor Fusion' approach. By combining physical sensors (for metal and water) with visual AI (for opacity and texture), we achieve a high reliability rate across diverse waste types.\"")

add_heading(document, 'Q: How does the IoT component work?', 3)
add_paragraph(document, "A: \"The bin is Internet-connected. Using the Blynk App, we can remotely monitor the fill levels of each compartment. This enables efficient route planning for waste collection trucks, as they only need to visit bins that are actually full.\"")

document.save('SmartBin_Project_Report.docx')
print("Document created successfully.")
