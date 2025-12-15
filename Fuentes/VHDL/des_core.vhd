library IEEE;
use IEEE.std_logic_1164.all;
use IEEE.numeric_std.all;

use work.des_pkg.all;

entity des_core is
    port (
        clk : in std_logic;
        rst : in std_logic;
        start : in std_logic;
        data_i : in std_logic_vector(63 downto 0);
        subkeys_i : in subkey_array;
        sk_done_i : in std_logic;
        data_o : out std_logic_vector(63 downto 0);
        done_o : out std_logic
    );
end entity;

architecture des_core_arq of des_core is

    signal data : std_logic_vector(63 downto 0);
    signal subkeys : subkey_array;

    signal L_reg : std_logic_vector(31 downto 0);
    signal R_reg : std_logic_vector(31 downto 0);
    signal L_next : std_logic_vector(31 downto 0);
    signal R_next : std_logic_vector(31 downto 0);

    signal start_latched : std_logic;

    signal round_cnt : integer range 0 to 16 := 0;

    signal current_state, next_state : DES_state_type;

    -- Funcion de permutación inicial
    function permute_IP(input_vector : std_logic_vector(63 downto 0)) return std_logic_vector is
        variable ip_result : std_logic_vector(63 downto 0);
    begin
        for i in 0 to 63 loop
            ip_result(63 - i) := input_vector(64 - IP_TABLE(i));
        end loop;
        return ip_result;
    end function;

    -- Funcion de permutacion con expansion
    function expansion_E(R_in : std_logic_vector(31 downto 0)) return std_logic_vector is
        variable E_out : std_logic_vector(47 downto 0);
    begin
        for i in 0 to 47 loop
            E_out(47 - i) := R_in(32 - EXPANSION_TABLE(i));
        end loop;
        return E_out;
    end function;

    -- Funcion para aplicar S-boxes
    function apply_sboxes(input48 : std_logic_vector(47 downto 0)) return std_logic_vector is
        variable output32 : std_logic_vector(31 downto 0);
        variable B : std_logic_vector(5 downto 0);
        variable row : unsigned(1 downto 0);
        variable column : unsigned(3 downto 0);
        variable s_val : integer;
        variable s_bits : std_logic_vector(3 downto 0);
    begin
        for i in 0 to 7 loop
            -- Extrae 6 bits del bloque (de izquierda a derecha)
            B := input48(47 - i * 6 downto 42 - i * 6);

            -- Calcula fila y columna
            row := unsigned(std_logic_vector'(B(5) & B(0)));
            column := unsigned(B(4 downto 1));

            -- Valor entero de la S-box
            s_val := S_BOXES(i)(to_integer(row), to_integer(column));

            -- Convierte a std_logic_vector de 4 bits
            s_bits := std_logic_vector(to_unsigned(s_val, 4));

            -- Coloca el resultado en la posición correspondiente
            output32(31 - i * 4 downto 28 - i * 4) := s_bits;
        end loop;
        return output32;
    end function;

    -- Permutacion despues de las S-BOX
    function permutation_P(input32 : std_logic_vector(31 downto 0)) return std_logic_vector is
        variable output32 : std_logic_vector(31 downto 0);
    begin
        for i in 0 to 31 loop
            output32(31 - i) := input32(32 - P_TABLE(i));
        end loop;
        return output32;
    end function;

    --Permutacion final 
    function permute_FP(input64 : std_logic_vector(63 downto 0)) return std_logic_vector is
        variable output64 : std_logic_vector(63 downto 0);
    begin
        for i in 0 to 63 loop
            output64(63 - i) := input64(64 - FP_TABLE(i));
        end loop;
        return output64;
    end function;

begin

    -- Registro de estado
    process (clk)
        variable ip_result : std_logic_vector(63 downto 0);
        variable L_tmp : std_logic_vector(31 downto 0);
        variable R_tmp : std_logic_vector(31 downto 0);
        variable E_tmp : std_logic_vector(47 downto 0);
        variable xor_tmp : std_logic_vector(47 downto 0);
        variable sbox_out : std_logic_vector(31 downto 0);
        variable perm_out : std_logic_vector(31 downto 0);

    begin
        if rising_edge(clk) then
            if rst = '1' then
                current_state <= IDLE;
                round_cnt <= 0;
                L_reg <= (others => '0');
                R_reg <= (others => '0');
                subkeys <= (others => (others => '0'));
                data_o <= (others => '0');
                done_o <= '0';
                start_latched <= '0';
            else
                current_state <= next_state;

                case current_state is
                    when IDLE =>
                        if start = '1' then
                            start_latched <= '1';
                            done_o <= '0';
                        end if;
                        round_cnt <= 0;
                        
                    when LOAD_SUBKEYS =>
                        subkeys <= subkeys_i;

                    when INIT_PERM =>
                        ip_result := permute_IP(data_i);
                        L_reg <= ip_result(63 downto 32);
                        R_reg <= ip_result(31 downto 0);

                    when ROUND_PROC =>
                        -- division del bloque
                        L_tmp := L_reg;
                        R_tmp := R_reg;

                        -- Permutacion con expansion
                        E_tmp := expansion_E(R_tmp);

                        -- XOR con la subclave correspondiente 
                        xor_tmp := E_tmp xor subkeys(round_cnt); -- Usar la subclave actual

                        -- Sustitución por S-Boxes
                        sbox_out := apply_sboxes(xor_tmp);

                        -- Se aplica permutacion
                        perm_out := permutation_P(sbox_out);

                        -- Ronda DES
                        L_reg <= R_tmp;
                        R_reg <= L_tmp xor perm_out;

                        if round_cnt < 15 then
                            round_cnt <= round_cnt + 1;
                        end if;

                    when FINAL_PERM =>
                        -- Intercambio de lados antes de la permutación final
                        data <= permute_FP(R_reg & L_reg);

                    when DONE =>
                        data_o <= data;
                        done_o <= '1';
                        start_latched <= '0';
                    when others =>
                        null;
                end case;
            end if;
        end if;
    end process;

    -- Lógica de transición de estados
    process (current_state, start, sk_done_i, round_cnt)
    begin
        case current_state is
            when IDLE =>
                if start_latched = '1' and sk_done_i = '1' then
                    next_state <= LOAD_SUBKEYS;
                else
                    next_state <= IDLE;
                end if;
            when LOAD_SUBKEYS =>
                next_state <= INIT_PERM;

            when INIT_PERM =>
                next_state <= ROUND_PROC;

            when ROUND_PROC =>
                if round_cnt = 15 then
                    next_state <= FINAL_PERM;
                else
                    next_state <= ROUND_PROC;
                end if;
            when FINAL_PERM =>
                next_state <= DONE;

            when DONE =>
                next_state <= IDLE;
            when others =>
                next_state <= IDLE;
        end case;
    end process;

end architecture;