from flask import Flask, request, jsonify
from sendgrid import SendGridAPIClient
from sendgrid.helpers.mail import Mail
import base64
import os

app = Flask(__name__)

@app.route("/send-email", methods=["POST"])
def send_email():
    data = request.get_json()
    label = data.get("label")
    confidence = data.get("confidence")
    image_base64 = data.get("image")  # Base64 snapshot

    # Optional: Save image locally
    if image_base64:
        with open("snapshot.jpg", "wb") as f:
            f.write(base64.b64decode(image_base64))

    message = Mail(
        from_email="danielkadurha@gmail.com",
        to_emails="mkucongolesecommunity@gmail.com",
        subject=f"Object Detected: {label}",
        html_content=f"<strong>Detected: {label} (Confidence: {confidence})</strong>"
    )

    try:
        sg = SendGridAPIClient(os.environ.get("SENDGRID_API_KEY"))
        response = sg.send(message)
        return jsonify({"status": "Email sent", "code": response.status_code})
    except Exception as e:
        return jsonify({"error": str(e)}), 500

if __name__ == "__main__":
    app.run(host="0.0.0.0", port=5000)
