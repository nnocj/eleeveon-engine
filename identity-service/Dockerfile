FROM quay.io/keycloak/keycloak:26.8.2-3

WORKDIR /opt/keycloak

ENV KC_DB=postgres

RUN java -version

RUN /opt/keycloak/bin/kc.sh build --db=postgres

COPY start.sh /opt/keycloak/start-eleeveon.sh

EXPOSE 10000

ENTRYPOINT ["/bin/bash", "/opt/keycloak/start-eleeveon.sh"]

CMD ["start", "--optimized", "--verbose"]
